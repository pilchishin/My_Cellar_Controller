#ifndef HTU_H
#define HTU_H

#include <Adafruit_HTU21DF.h>

class Htu {
public:
    Htu();
    bool init();
    void read();
    bool status();

    float temperature;
    float humidity;

private:
    Adafruit_HTU21DF htu;
    bool isReady;
};

#endif // HTU_H
