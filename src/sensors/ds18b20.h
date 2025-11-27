#ifndef DS18B20_H
#define DS18B20_H

#include <OneWire.h>
#include <DallasTemperature.h>
#include "../core/config.h" // Подключаем конфиг для доступа к пину

class Ds18b20 {
public:
    // Конструктор принимает пин, к которому подключен датчик
    Ds18b20(uint8_t pin);

    void init();
    void read();
    bool status();

    float temperature;

private:
    OneWire oneWire;
    DallasTemperature sensors;
    bool isReady;
    DeviceAddress sensorAddress; // Адрес датчика на шине
};

#endif // DS18B20_H
