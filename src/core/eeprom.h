#ifndef EEPROM_H
#define EEPROM_H

#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

// --- Структура данных для хранения в EEPROM ---
// ВАЖНО: Размер этой структуры должен быть таким, чтобы
// EEPROM_RING_BUFFER_COPIES * sizeof(PersistentData) помещалось в EEPROM (1024 байта для Nano)
struct PersistentData {
    // --- Метаданные ---
    uint32_t sequence;     // Порядковый номер записи для определения самой новой
    uint16_t crc;          // Контрольная сумма CRC16

    // --- Статистика ---
    uint32_t fan_run_time_seconds;      // Общее время работы вентилятора (сек)
    uint32_t ozone_run_time_seconds;    // Общее время работы озонатора (сек)
    uint16_t ozone_cycles_count;        // Количество полных циклов озонирования
    uint16_t watchdog_resets;           // Количество сбросов по WDT

    // --- Калибровки (пример) ---
    float temp_offset_inside;
    float temp_offset_outside;
    float humidity_offset_inside;
    float humidity_offset_outside;

    // --- Временные метки ---
    uint32_t last_ozone_cycle_timestamp; // Время (unix time) последнего запуска цикла озонатора
};

class EepromManager {
public:
    EepromManager();

    // Загрузка данных из EEPROM
    // Сканирует кольцевой буфер, находит последнюю валидную запись
    bool load();

    // Сохранение текущих данных в EEPROM
    // Записывает данные в следующую ячейку кольцевого буфера
    void save();

    // --- Методы для обновления данных в памяти ---
    void setFanRunTime(uint32_t seconds);
    void setOzoneRunTime(uint32_t seconds);
    void setOzoneCyclesCount(uint16_t count);
    void setWatchdogResets(uint16_t count);
    // ... другие сеттеры для статистики и калибровок ...

    // --- Методы для получения данных из памяти ---
    uint32_t getFanRunTime();
    // ... другие геттеры ...

    PersistentData getData(); // Получить всю структуру данных

private:
    PersistentData currentData; // Данные, находящиеся в оперативной памяти
    int currentSlot;            // Текущая ячейка в кольцевом буфере для записи

    // Вычисление CRC16-Modbus
    uint16_t calculateCRC(const uint8_t* data, size_t length);
};

#endif // EEPROM_H
