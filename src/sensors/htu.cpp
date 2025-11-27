#include "htu.h"
#include <Wire.h>

// Конструктор класса
Htu::Htu() {
    isReady = false; // Изначально датчик не готов
    temperature = 0.0;
    humidity = 0.0;
}

// Инициализация датчика
bool Htu::init() {
    // Пытаемся найти датчик HTU21D по стандартному I2C адресу (0x40)
    // begin() вернет true, если датчик найден и инициализирован
    isReady = htu.begin();
    return isReady;
}

// Чтение данных с датчика
void Htu::read() {
    if (isReady) {
        // Если датчик готов, считываем показания
        temperature = htu.readTemperature();       // Температура в градусах Цельсия
        humidity = htu.readHumidity();             // Относительная влажность в %
    }
}

// Возвращает статус готовности датчика
bool Htu::status() {
    return isReady;
}
