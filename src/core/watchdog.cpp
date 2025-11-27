#include "watchdog.h"

// --- Конструктор ---
Watchdog::Watchdog() {
    resetCount = 0;
}

// --- Публичные методы ---

void Watchdog::init(int initial_reset_count) {
    // Устанавливаем начальное значение счетчика, загруженное из EEPROM
    resetCount = initial_reset_count;

    // Проверяем флаг сброса от WDT в регистре MCUSR
    if (MCUSR & (1 << WDRF)) {
        // Если сброс был вызван WDT, инкрементируем счетчик в памяти
        resetCount++;
    }

    // Очищаем регистр флагов сброса
    MCUSR = 0;

    // Включаем Watchdog Timer
    wdt_enable(WDTO_8S);
}

void Watchdog::reset() {
    wdt_reset();
}

uint16_t Watchdog::getResetCount() {
    return resetCount;
}
