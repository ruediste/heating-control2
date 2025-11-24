#include <Arduino.h>

#include "FS.h"
#include "LittleFS.h"
#include <esp_spi_flash.h>
#include "ArduinoNvs.h"
#include <WiFi.h>
#include <AsyncTCP.h>
#include <md/esp_md.h>

#include "AsyncJson.h"
#include "ArduinoJson.h"
#include "system/wifiManager.h"
#include "system/webServer.h"
#include "system/systemStatus.h"
#include "system/websocket.h"
#include "dataLogging.h"
#include "temperatureLogger.h"
#include "system/sntpClient.h"
#include "lwip/tcp.h"
#include "esp_log.h"

#define LED 2
namespace main
{
  static const char *TAG = "main";

  fs::LittleFSFS dataFS;

  void printDirectory(File dir, int numTabs = 3)
  {
    while (true)
    {
      File entry = dir.openNextFile();
      if (!entry)
      {
        // no more files
        break;
      }
      String line;
      for (uint8_t i = 0; i < numTabs; i++)
      {
        line += "\t";
      }
      line += entry.name();
      if (entry.isDirectory())
      {
        line += "/";
        ESP_LOGI(TAG, "%s", line.c_str());
        printDirectory(entry, numTabs + 1);
      }
      else
      {
        // files have sizes, directories do not
        line += "\t\t";
        line += String(entry.size());
        ESP_LOGI(TAG, "%s", line.c_str());
      }
      entry.close();
    }
  }

  void printFs(fs::LittleFSFS &fs)
  {
    // Get all information of your FFat

    unsigned int totalBytes = fs.totalBytes();
    unsigned int usedBytes = fs.usedBytes();

    ESP_LOGI(TAG, "File system info.");

    ESP_LOGI(TAG, "Total space:      %u byte", totalBytes);
    ESP_LOGI(TAG, "Total space used: %u byte", usedBytes);
    ESP_LOGI(TAG, "Printing filesystem structure and sizes.");

    // Open dir folder
    File dir = fs.open("/");
    // Cycle all the content
    printDirectory(dir);
  }

  void setup()
  {
    // Serial.begin(115200);
    // pinMode(LED, OUTPUT);

    analogReadResolution(12);

    NVS.begin();

    ESP_LOGI(TAG, "Initializing LittleFS...");
    if (LittleFS.begin(false, "/littlefs", 10, "frontend"))
    {
      ESP_LOGI(TAG, "LittleFS initialized successfully");
    }
    else
    {
      ESP_LOGE(TAG, "Failed to initialize LittleFS");
    }

    printFs(LittleFS);

    // start modules
    dataLogging::clear();
    wifiManager::setup();
    systemStatus::setup();
    websocket::setup();
    webServer::setup();
    // temperatureLogger::setup();
    // dataLogging::initialize();
    sntpClient::setup();
    ESP_LOGI(TAG, "Setup complete");
  }

  unsigned long lastLogTime = 0;

  void loop()
  {
    // output a log message every second
    unsigned long currentTime = millis();
    if (currentTime - lastLogTime >= 1000)
    {
      lastLogTime = currentTime;
      ESP_LOGI(TAG, "System running. Uptime: %lu seconds", currentTime / 1000);
    }
    wifiManager::loop();
    websocket::loop();
    // temperatureLogger::loop();

    delay(1);
  }

}

void setup()
{
  main::setup();
}

void loop()
{
  main::loop();
}
extern "C"
{

  // void app_main(void)
  // {
  //   main::setup();
  //   while (true)
  //   {
  //     main::loop();
  //   }
  // }

  // int mbedtls_md5_starts(mbedtls_md5_context *ctx)
  // {
  //   return esp_md5_init_ret(ctx);
  // }
}

IPAddress AsyncClient::localIP() const
{
#if ESP_IDF_VERSION_MAJOR < 5
  return IPAddress(getLocalAddress());
#else
  if (!_pcb)
  {
    return IPAddress();
  }
  IPAddress ip;
  ip.from_ip_addr_t(&(_pcb->local_ip));
  return ip;
#endif
}