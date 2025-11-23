#pragma once
#include <cstdint>
#include <memory>
#include "Bitset.h"
#ifndef UNIT_TESTING
#include <esp_partition.h>
#else
#include "../test/partitionStub.h"
#endif

namespace dataLogging
{
    extern const esp_partition_t *partition;

    const uint32_t pageSize = 4096;
    const uint64_t TIMESTAMP_OFFSET = 1577836800ULL; // Offset for 2020-01-01 00:00:00 UTC

    struct __attribute__((packed)) PageHeader
    {
        uint16_t sequenceNr;
        uint16_t lastPage;
        uint16_t nextPage;
        uint8_t bufferId;
    };

    struct RingBuffer
    {
        uint16_t maxSequenceNr;
        uint16_t maxPage;
        uint16_t minPage;
        uint16_t pageCount;

        size_t activePageOffset() const
        {
            return maxPage * pageSize;
        }
    };
    extern RingBuffer *buffers;

    struct DataStream
    {
        uint8_t dataPoints;
        uint8_t buffer;
        uint16_t entriesPerPage;
        uint16_t emptyBitsetSize;

        int entrySize()
        {
            return sizeof(uint32_t) + sizeof(uint16_t) * dataPoints;
        }

        Bitset readEmptyEntryBitset()
        {
            return readEmptyEntryBitset(buffers[buffer].maxPage);
        }

        Bitset readEmptyEntryBitset(uint16_t page)
        {
            Bitset bitset(entriesPerPage);
            esp_partition_read(partition, page * pageSize + sizeof(PageHeader), bitset.data(), bitset.numBytes());
            return bitset;
        }

        void writeEmptyEntryBitset(Bitset &bitset)
        {
            esp_partition_write(partition, buffers[buffer].activePageOffset() + sizeof(PageHeader), bitset.data(), bitset.numBytes());
        }
    };

    struct DataStreamIterator
    {
        DataStream *stream;
        uint8_t *buffer;
        uint16_t entryCount;
        uint16_t currentPage;

        uint16_t *getEntry(uint16_t index)
        {
            return (uint16_t *)(buffer + index * stream->entrySize() + sizeof(uint32_t));
        }

        uint64_t getTime(uint16_t index)
        {
            return static_cast<uint64_t>(*(uint32_t *)(buffer + index * stream->entrySize())) + TIMESTAMP_OFFSET;
        }

        DataStreamIterator(DataStream *s) : stream(s) {}
    };

    void clear();
    DataStream *addDataStream(int dataPoints);
    void initialize();
    void log(DataStream *stream, uint64_t time, uint16_t data[]);
    std::unique_ptr<DataStreamIterator> read(DataStream *stream);
    bool next(const std::unique_ptr<DataStreamIterator> &it);
    bool next(DataStreamIterator *it);
}
