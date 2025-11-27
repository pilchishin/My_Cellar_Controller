#include "ds18b20.h"

// Конструктор: инициализирует OneWire и DallasTemperature с указанным пином
Ds18b20::Ds18b20(uint8_t pin) : oneWire(pin), sensors(&oneWire) {
    isReady = false;
    temperature = DEVICE_DISCONNECTED_C; // Значение DallasTemperature при ошибке
}

// Инициализация датчика
void Ds18b20::init() {
    sensors.begin(); // Запускаем библиотеку

    // Пытаемся найти первый датчик на шине
    if (sensors.getAddress(sensorAddress, 0)) {
        // Если датчик найден, устанавливаем разрешение (9, 10, 11, или 12 бит)
        sensors.setResolution(sensorAddress, 12);
        isReady = true;
    } else {
        // Если датчик не найден
        isReady = false;
    }
}

// Чтение температуры
void Ds18b20::read() {
    if (isReady) {
        sensors.requestTemperatures(); // Отправляем команду на измерение температуры
        // Считываем температуру с датчика по его адресу
        float tempC = sensors.getTempC(sensorAddress);

        // Проверяем, что данные корректны
        if (tempC != DEVICE_DISCONNECTED_C) {
            temperature = tempC;
        } else {
            // В случае ошибки чтения, сбрасываем статус
            isReady = false;
            temperature = DEVICE_DISCONNECTED_C;
        }
    }
}

// Возвращает статус готовности датчика
bool Ds18b20::status() {
    // Дополнительно можно проверять, не отвалился ли датчик
    if (isReady && !sensors.isConnected(sensorAddress)) {
        isReady = false;
    }
    return isReady;
}
