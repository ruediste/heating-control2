#pragma once
#include "util.h"
namespace temperatureLogger
{
    extern util::TemperatureReference reference;
    void setup();
    void loop();
    void storeReference();

}
