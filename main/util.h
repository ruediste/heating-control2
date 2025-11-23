#pragma once

#include <cstdint>
#include <Arduino.h>

namespace util
{
    struct TemperatureReference
    {
        double adcFraction1;
        double t1;
        double adcFraction2;
        double t2;
    };

    inline float toResistance(float adcFraction)
    {
        // calculate resistance of thermistor
        // ADC: ADC reading (fraction)
        // AREF: ADC reference voltage

        // r1=thermistor (ADC-GND)
        // r2=reference (AREF-ADC)
        // i1=i2; u=r*i; i=u/r; u1/r1=u2/r2; r1/u1=r2/u2; r1=r2*u1/u2
        // u1=AREF*ADC
        // u2=AREF-u1;
        // r1=r2*AREF*ADC/(AREF-AREF*ADC)
        // r1=r2*ADC/(1-ADC)
        if (abs(1 - adcFraction) < 1e-6)
        {
            return 1e5;
        }
        return (adcFraction) / (1 - adcFraction);
    }

    inline void calculateTemperatureCoefficients(TemperatureReference &ref, double &a, double &b)
    {
        auto logR1 = log(toResistance(ref.adcFraction1));
        auto logR2 = log(toResistance(ref.adcFraction2));
        auto t1_inv = 1 / (ref.t1 + 273.15);
        auto t2_inv = 1 / (ref.t2 + 273.15);
        auto logDiff = logR2 - logR1;

        if (abs(logDiff) < 1e-6)
        {
            a = 1;
            b = 1;
        }
        else
        {
            b = (t2_inv - t1_inv) / (logR2 - logR1);
            a = t1_inv - logR1 * b;
        }
    }

    inline double toTemperature(double adcFraction, double a, double b)
    {
        return 1. / (a + b * log(toResistance(adcFraction))) - 273.15;
    }
}