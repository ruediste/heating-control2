#include "sntpClient.h"
#include "esp_sntp.h"
#include <WiFi.h>
#include "time.h"

namespace sntpClient
{
    volatile bool synchronized;
    void timeavailable(struct timeval *t)
    {
        synchronized = true;
    }

    bool timeSynchronized()
    {
        return synchronized;
    }

    void setup()
    {
        synchronized = false;
        sntp_set_time_sync_notification_cb(timeavailable);
        sntp_set_sync_mode(SNTP_SYNC_MODE_SMOOTH);
        configTzTime("europe/Zurich", "pool.ntp.org", "time.nist.gov");
    }
}