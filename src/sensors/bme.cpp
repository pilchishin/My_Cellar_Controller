#include "bme.h"
#include <Wire.h>

// Конструктор класса
Bme::Bme() {
    isReady = false; // Изначально датчик не готов
    temperature = 0.0;
    humidity = 0.0;
    pressure = 0.0;
}

// Инициализация датчика
bool Bme::init() {
    // Пытаемся найти датчик BME280 по стандартному I2C адресу (0x77 или 0x76)
    // begin() вернет true, если датчик найден и инициализирован
    isReady = bme.begin();
    return isReady;
}

// Чтение данных с датчика
void Bme::read() {
    if (isReady) {
        // Если датчик готов, считываем показания
        temperature = bme.readTemperature();       // Температура в градусах Цельсия
        humidity = bme.readHumidity();             // Относительная влажность в %
        pressure = bme.readPressure() / 100.0F;    // Давление в гектопаскалях (гПа)
    }
}

// Возвращает статус готовности датчика
bool Bme::status() {
    return isReady;
}
