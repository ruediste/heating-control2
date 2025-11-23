#include "temperatureLogger.h"
#include "ArduinoNvs.h"
#include "util.h"
#include <Arduino.h>
#include "dataLogging.h"
#include "system/sntpClient.h"
#include "system/webServer.h"
#include "AsyncJson.h"

namespace temperatureLogger
{
    util::TemperatureReference reference;
    double a;
    double b;

    const String KEY = "temp";
    const int pin = 32;

    dataLogging::DataStream *stream;
    unsigned long lastRead;

    struct DataSender
    {
        const static int bufSize = 256;
        std::unique_ptr<dataLogging::DataStreamIterator> it = dataLogging::read(stream);
        char buf[bufSize];
        int bufPos = 0;
        int bufEnd = 0;
        int entryIndex = 0;

        DataSender()
        {
            buf[bufEnd++] = '[';
        }
        size_t callback(uint8_t *buffer, size_t maxLen, size_t index)
        {
            // Write up to "maxLen" bytes into "buffer" and return the amount written.
            // index equals the amount of bytes that have been already sent
            // You will be asked for more data until 0 is returned
            // Keep in mind that you can not delay or yield waiting for more data!

            if (bufPos == bufEnd)
            {
                // make sure an entry is available
                if (entryIndex >= it->entryCount)
                {
                    if (dataLogging::next(it))
                    {
                        entryIndex = 0;
                    }
                    else
                    {
                        delete this;
                        return 0;
                    }
                }
                bufPos = bufEnd = 0;
                buf[bufEnd++] = '[';
                bufEnd += sprintf(buf + bufEnd, PRIu64, it->getTime(entryIndex));
                buf[bufEnd++] = ',';

                auto entry = it->getEntry(entryIndex);
                for (int i = 0; i < stream->dataPoints; i++)
                {
                    bufEnd += sprintf(buf + bufEnd, PRIu16, entry[i]);
                    buf[bufEnd++] = ',';
                }
                buf[bufEnd++] = ']';
                buf[bufEnd++] = ',';
                buf[bufEnd++] = '\n';

                entryIndex++;
            }

            size_t count = bufEnd - bufPos;
            if (count > maxLen)
                count = maxLen;

            memcpy(buffer, buf + bufPos, count);

            bufPos += count;
            return count;
        }
    };

    void
    setup()
    {
        reference.adcFraction1 = NVS.getFloat(KEY + "v1", 0);
        reference.t1 = NVS.getFloat(KEY + "t1", 0);
        reference.adcFraction2 = NVS.getFloat(KEY + "v2", 0);
        reference.t2 = NVS.getFloat(KEY + "t2", 0);
        util::calculateTemperatureCoefficients(reference, a, b);

        pinMode(pin, ANALOG);
        lastRead = 0;

        stream = dataLogging::addDataStream(1);

        webServer::server.on(
            "/api/data", HTTP_GET, [](AsyncWebServerRequest *request)
            {
                auto sender=new DataSender();
                AsyncWebServerResponse *response = request->beginChunkedResponse("application/json", 
                    [sender](uint8_t* buffer, size_t maxLen, size_t index) -> size_t {
                        return sender->callback(buffer, maxLen, index);
                    }); 
                request->send(response); });
    }

    void loop()
    {
        if (!sntpClient::timeSynchronized())
            return;

        auto now = millis();
        if (now - lastRead > 10 * 1000) // log every 10s
        {
            auto value = analogRead(pin) / 4096.;
            auto temp = util::toTemperature(value, a, b);
            uint16_t tempData[1];
            tempData[0] = static_cast<uint16_t>(temp * 100);
            struct timeval tv_now;
            gettimeofday(&tv_now, NULL);
            dataLogging::log(stream, tv_now.tv_sec, tempData);
        }
    }

    void storeReference()
    {
        NVS.setFloat(KEY + "v1", reference.adcFraction1);
        NVS.setFloat(KEY + "t1", reference.t1);
        NVS.setFloat(KEY + "v2", reference.adcFraction2);
        NVS.setFloat(KEY + "t2", reference.t2);
        NVS.commit();
        util::calculateTemperatureCoefficients(reference, a, b);
    }
}
