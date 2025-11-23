#include "dataLogging.h"
#include <limits>
#include <vector>
#include <memory>   // Required for std::unique_ptr
#include "Bitset.h" // Include the new Bitset class

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>  // Required for printf
#include <cstdarg> // Required for varargs

namespace dataLogging
{
    const esp_partition_t *partition;
    uint16_t pageCount;

    int ringBufferCount;

    RingBuffer *buffers;

    std::unique_ptr<Bitset> emptyPagesBitset;

    uint16_t allocateNewActivePage(uint8_t bufferId)
    {
        PageHeader pageHeader;

        // search for an empty page
        int16_t emptyPageIndex = emptyPagesBitset->findFirstSet(); // Use Bitset method
        if (emptyPageIndex != -1)
        {
            emptyPagesBitset->clear(emptyPageIndex); // Use Bitset method
        }
        else
        {

            // find the ring buffer with most pages
            int16_t bufferToEvict = -1;
            uint16_t maxPages = 0;
            for (int i = 0; i < ringBufferCount; ++i)
            {
                if (buffers[i].pageCount >= maxPages)
                {
                    maxPages = buffers[i].pageCount;
                    bufferToEvict = i;
                }
            }

            // remove the min page of the buffer
            uint16_t pageToEvict = buffers[bufferToEvict].minPage;
            esp_partition_read(partition, pageToEvict * pageSize, &pageHeader, sizeof(pageHeader));

            buffers[bufferToEvict].pageCount--;
            buffers[bufferToEvict].minPage = pageHeader.nextPage; // Update minPage to the next page in the ring
            esp_partition_erase_range(partition, pageToEvict * pageSize, pageSize);

            emptyPageIndex = pageToEvict;
        }

        // update nexPage in currently active page
        if (buffers[bufferId].pageCount > 0)
        {
            esp_partition_read(partition, buffers[bufferId].maxPage * pageSize, &pageHeader, sizeof(pageHeader));
            pageHeader.nextPage = emptyPageIndex;
            esp_partition_write(partition, buffers[bufferId].maxPage * pageSize, &pageHeader, sizeof(pageHeader));
        }

        // initialize new active page
        pageHeader.bufferId = bufferId;
        pageHeader.lastPage = buffers[bufferId].maxPage;
        pageHeader.nextPage = 0xffff;
        pageHeader.sequenceNr = ++buffers[bufferId].maxSequenceNr;
        esp_partition_write(partition, emptyPageIndex * pageSize, &pageHeader, sizeof(pageHeader));
        buffers[bufferId].maxPage = emptyPageIndex;
        buffers[bufferId].pageCount++;

        return emptyPageIndex;
    }

    void initialize()
    {
        buffers = static_cast<RingBuffer *>(malloc(ringBufferCount * sizeof(RingBuffer)));
        partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_UNDEFINED, "ring");
        pageCount = partition->size / pageSize;

        emptyPagesBitset = std::unique_ptr<Bitset>(new Bitset(pageCount));

        // initialize buffers
        uint16_t minSequenceNr[ringBufferCount];
        for (int i = 0; i < ringBufferCount; i++)
        {
            buffers[i].maxSequenceNr = 0xffff;
            buffers[i].maxPage = 0xffff;
            buffers[i].minPage = 0xffff;
            buffers[i].pageCount = 0;
            minSequenceNr[i] = 0xffff;
        }

        // scan partition
        PageHeader header;
        for (int i = 0; i < pageCount; i++)
        {
            esp_partition_read(partition, i * pageSize, &header, sizeof(header));
            if (header.bufferId == 0xff)
            {
                emptyPagesBitset->set(i); // Use Bitset method
            }
            else
            {
                emptyPagesBitset->clear(i); // Use Bitset method
                if (header.bufferId < ringBufferCount)
                {
                    if (buffers[header.bufferId].pageCount == 0 || header.sequenceNr > buffers[header.bufferId].maxSequenceNr)
                    {
                        buffers[header.bufferId].maxSequenceNr = header.sequenceNr;
                        buffers[header.bufferId].maxPage = i;
                    }
                    if (buffers[header.bufferId].pageCount == 0 || header.sequenceNr < minSequenceNr[header.bufferId])
                    {
                        minSequenceNr[header.bufferId] = header.sequenceNr;
                        buffers[header.bufferId].minPage = i;
                    }

                    buffers[header.bufferId].pageCount++;
                }
            }
        }

        // determine min/max
        for (int i = 0; i < ringBufferCount; i++)
        {

            if (buffers[i].pageCount == 0)
            {
                // no page found for buffer
                allocateNewActivePage(i);
                buffers[i].minPage = buffers[i].maxPage;
            }
            else
            {
                auto diff = buffers[i].maxSequenceNr - minSequenceNr[i];

                if (diff > 1 << 14)
                {
                    // there was an overflow, switch min and max
                    uint16_t tempPage = buffers[i].minPage;
                    buffers[i].minPage = buffers[i].maxPage;
                    buffers[i].maxPage = tempPage;

                    uint16_t tempSequenceNr = minSequenceNr[i];
                    minSequenceNr[i] = buffers[i].maxSequenceNr;
                    buffers[i].maxSequenceNr = tempSequenceNr;
                }
            }
        }

        // TODO: check the next entry in each data stream is still unwritten, even if the empty bitset says the entry is empty
    }

    std::vector<std::unique_ptr<DataStream>> dataStreams;

    void clear()
    {
        ringBufferCount = 0;
        dataStreams.clear();
        emptyPagesBitset.reset();
    }

    DataStream *addDataStream(int dataPoints)
    {
        std::unique_ptr<DataStream> stream(new DataStream());
        stream->dataPoints = dataPoints;
        stream->buffer = ringBufferCount++;
        stream->entriesPerPage = (pageSize - sizeof(PageHeader)) * 8 / (stream->entrySize() * 8 + 1); // plus one bit in the bitmap
        stream->emptyBitsetSize = (stream->entriesPerPage + 7) / 8;
        stream->entriesPerPage = (pageSize - sizeof(PageHeader) - stream->emptyBitsetSize) / stream->entrySize();
        DataStream *result = stream.get();
        dataStreams.push_back(std::move(stream));
        return result;
    }

    void log(DataStream *stream, uint64_t time, uint16_t data[])
    {
        auto &buffer = buffers[stream->buffer];

        Bitset emptyBitset = stream->readEmptyEntryBitset();
        auto emptyIndex = emptyBitset.findFirstSet();
        if (emptyIndex < 0)
        {
            allocateNewActivePage(stream->buffer);
            emptyIndex = 0;
            emptyBitset.setAll();
        }
        auto offset = buffer.activePageOffset() + sizeof(PageHeader) + emptyBitset.numBytes() + emptyIndex * stream->entrySize();
        uint32_t time32 = static_cast<uint32_t>(time - TIMESTAMP_OFFSET);
        esp_partition_write(partition, offset, &time32, sizeof(uint32_t));
        esp_partition_write(partition, offset + sizeof(uint32_t), data, stream->entrySize() - sizeof(uint32_t));

        emptyBitset.clear(emptyIndex);
        stream->writeEmptyEntryBitset(emptyBitset);
    }

    std::unique_ptr<DataStreamIterator> read(DataStream *stream)
    {
        std::unique_ptr<DataStreamIterator> result(new DataStreamIterator(stream));
        auto &buffer = buffers[stream->buffer];

        result->currentPage = buffer.minPage;
        result->buffer = static_cast<uint8_t *>(malloc(stream->entriesPerPage * stream->entrySize()));

        auto offset = result->currentPage * pageSize;

        Bitset emptyBitset = stream->readEmptyEntryBitset(result->currentPage);

        result->entryCount = emptyBitset.countCleared();
        esp_partition_read(partition, offset + sizeof(PageHeader) + emptyBitset.numBytes(), result->buffer, result->entryCount * stream->entrySize());

        return result;
    }

    bool next(const std::unique_ptr<DataStreamIterator> &it)
    {
        return next(it.get());
    }

    bool next(DataStreamIterator *it)
    {
        auto &stream = *it->stream;
        auto &buffer = buffers[stream.buffer];
        if (buffer.maxPage == it->currentPage)
        {
            return false;
        }

        PageHeader header;

        auto offset = it->currentPage * pageSize;
        esp_partition_read(partition, offset, &header, sizeof(PageHeader));

        it->currentPage = header.nextPage;
        offset = it->currentPage * pageSize;

        Bitset emptyBitset = stream.readEmptyEntryBitset(it->currentPage);

        it->entryCount = emptyBitset.countCleared();
        esp_partition_read(partition, offset + sizeof(PageHeader) + emptyBitset.numBytes(), it->buffer, it->entryCount * stream.entrySize());

        return true;
    }
}
