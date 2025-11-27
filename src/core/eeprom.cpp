#include "eeprom.h"

EepromManager::EepromManager() {
    currentSlot = 0;
    // Инициализируем currentData значениями по умолчанию
    memset(&currentData, 0, sizeof(PersistentData));
}

bool EepromManager::load() {
    uint32_t latest_sequence = 0;
    int best_slot = -1;
    bool data_found = false;

    // Сканируем все ячейки в кольцевом буфере
    for (int i = 0; i < EEPROM_RING_BUFFER_COPIES; ++i) {
        PersistentData temp_data;
        int address = i * sizeof(PersistentData);
        EEPROM.get(address, temp_data);

        // Проверяем CRC
        uint16_t crc = calculateCRC((uint8_t*)&temp_data + sizeof(uint16_t), sizeof(PersistentData) - sizeof(uint16_t));
        if (crc == temp_data.crc) {
            // CRC совпал, данные валидны. Ищем самую свежую запись.
            if (!data_found || temp_data.sequence > latest_sequence) {
                latest_sequence = temp_data.sequence;
                best_slot = i;
                data_found = true;
            }
        }
    }

    if (data_found) {
        // Загружаем самую свежую валидную запись
        EEPROM.get(best_slot * sizeof(PersistentData), currentData);
        currentSlot = best_slot;
        return true;
    } else {
        // Не найдено ни одной валидной записи, используем значения по умолчанию
        currentSlot = 0;
        return false;
    }
}

void EepromManager::save() {
    // Переходим к следующей ячейке в кольцевом буфере
    currentSlot = (currentSlot + 1) % EEPROM_RING_BUFFER_COPIES;

    // Увеличиваем порядковый номер записи
    currentData.sequence++;

    // Рассчитываем и сохраняем CRC
    // CRC рассчитывается для всех полей, КРОМЕ самого поля crc
    currentData.crc = calculateCRC((uint8_t*)&currentData + sizeof(uint16_t), sizeof(PersistentData) - sizeof(uint16_t));

    // Записываем всю структуру в EEPROM
    int address = currentSlot * sizeof(PersistentData);
    EEPROM.put(address, currentData);
}

// --- Сеттеры ---
void EepromManager::setFanRunTime(uint32_t seconds) { currentData.fan_run_time_seconds = seconds; }
void EepromManager::setOzoneRunTime(uint32_t seconds) { currentData.ozone_run_time_seconds = seconds; }
void EepromManager::setOzoneCyclesCount(uint16_t count) { currentData.ozone_cycles_count = count; }
void EepromManager::setWatchdogResets(uint16_t count) { currentData.watchdog_resets = count; }

// --- Геттеры ---
uint32_t EepromManager::getFanRunTime() { return currentData.fan_run_time_seconds; }
PersistentData EepromManager::getData() { return currentData; }


// --- Приватный метод: расчет CRC16-Modbus ---
uint16_t EepromManager::calculateCRC(const uint8_t* data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }
    return crc;
}
