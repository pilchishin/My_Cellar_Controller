#ifndef BME_H
#define BME_H

#include <Adafruit_BME280.h>

class Bme {
public:
    Bme();
    bool init();
    void read();
    bool status();

    float temperature;
    float humidity;
    float pressure;

private:
    Adafruit_BME280 bme;
    bool isReady;
};

#endif // BME_H
