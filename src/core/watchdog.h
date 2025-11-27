#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <avr/wdt.h>
#include "../core/config.h"

class Watchdog {
public:
    // Конструктор
    Watchdog();

    // Инициализация WDT
    // Проверяет причину сброса и, если нужно, инкрементирует счетчик в памяти
    void init(int initial_reset_count);

    // Сброс WDT. Должен вызываться регулярно в loop()
    void reset();

    // Получение количества срабатываний WDT из памяти
    uint16_t getResetCount();

private:
    uint16_t resetCount;
};

#endif // WATCHDOG_H
