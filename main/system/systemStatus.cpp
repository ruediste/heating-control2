#include <Arduino.h>
#include "systemStatus.h"
#include "webServer.h"
#include "AsyncJson.h"
#include "sntpClient.h"

namespace systemStatus
{
    void setup()
    {
        webServer::server.on(
            "/api/systemStatus", HTTP_GET, [](AsyncWebServerRequest *request)
            {
                 struct timeval tv_now;
            gettimeofday(&tv_now, NULL);
                                             AsyncJsonResponse *response = new AsyncJsonResponse();
                                             JsonVariant &root = response->getRoot();
                                             root["temperature"] = temperatureRead();
                                             root["hall"] = 0; //hallRead();
                                             root["freeHeap"] = esp_get_free_heap_size();
                                             root["ntpSynchronized"] = sntpClient::timeSynchronized();
                                             root["now"] = tv_now.tv_sec;
                                             response->setLength();
                                             request->send(response); });

        webServer::server.on("/api/restart", HTTP_POST, [](AsyncWebServerRequest *request)
                             { ESP.restart(); });
    }
} // namespace systemStatus