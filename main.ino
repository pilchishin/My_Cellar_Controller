#include "src/core/config.h"
#include "src/core/watchdog.h"
#include "src/core/eeprom.h"
#include "src/sensors/bme.h"
#include "src/sensors/htu.h"
#include "src/sensors/ds18b20.h"
#include "src/sensors/filter.h"
#include "src/logic/fan.h"
#include "src/logic/ozone.h"
#include "src/ui/lcd.h"
#include "src/ui/menu.h"
#include <Arduino.h>
#include <Wire.h>

// --- Создание объектов ---
EepromManager eepromManager;
Watchdog wdt;
Bme bme_outside;
Htu htu_inside;
Ds18b20 ds_inside(DS18B20_PIN);
Filter filter;
Fan fan;
Ozone ozone;
Lcd lcd;
Menu menu;

// --- Глобальные переменные ---
unsigned long lastSensorRead = 0;
unsigned long lastLcdUpdate = 0;
unsigned long lastEepromSave = 0;
bool system_error = false;
bool button_pressed_flag = false;

// --- Переменные для сбора статистики ---
unsigned long fan_run_time_ms = 0;
unsigned long ozone_run_time_ms = 0;
unsigned long last_stats_update_time = 0;
FanState prev_fan_state = FAN_IDLE;
OzonatorState prev_ozone_state = OZONE_IDLE;

// --- Прототипы функций ---
void readSensors();
void handleButtons();
void checkSensors();
void updateStatistics();

// --- SETUP ---
void setup() {
    // Загружаем данные из EEPROM (должно быть до инициализации WDT)
    eepromManager.load();
    PersistentData savedData = eepromManager.getData();

    // Инициализируем WDT, передавая ему загруженный счетчик
    wdt.init(savedData.watchdog_resets);

    Serial.begin(9600);
    Wire.begin();

    pinMode(BUTTON_OK, INPUT_PULLUP);
    pinMode(BUTTON_UP, INPUT_PULLUP);
    pinMode(BUTTON_DOWN, INPUT_PULLUP);

    lcd.init();

    if (!bme_outside.init()) { system_error = true; lcd.displayError("BME280 fail"); }
    if (!htu_inside.init()) { system_error = true; lcd.displayError("HTU21D fail"); }
    ds_inside.init();

    fan.init();
    ozone.init(&fan);
    menu.init(&lcd, &fan, &ozone);

    readSensors();
    checkSensors();
}

// --- LOOP ---
void loop() {
    wdt.reset();

    if (system_error) return;

    unsigned long now = millis();

    if (now - lastSensorRead >= SENSOR_INTERVAL_MS) {
        readSensors();
        checkSensors();
        lastSensorRead = now;
    }

    handleButtons();
    menu.update(now);

    FilteredData currentData = filter.getFilteredData();
    fan.evaluate(currentData, ozone.getState(), system_error, now);
    ozone.evaluate(currentData, lcd.isBacklightOn(), button_pressed_flag, system_error, now);

    if (now - lastLcdUpdate >= LCD_UPDATE_INTERVAL_MS) {
        lcd.update(fan.getState(), ozone.getState(), currentData, menu.getCurrentScreen());
        lastLcdUpdate = now;
    }

    // Периодическое сохранение в EEPROM
    if (now - lastEepromSave >= EEPROM_SAVE_INTERVAL_MS) {
        updateStatistics(); // Обновляем данные перед сохранением
        eepromManager.save();
        lastEepromSave = now;
    }

    button_pressed_flag = false;

    // --- Логика сбора статистики ---
    unsigned long delta = now - last_stats_update_time;

    // Вентилятор
    FanState current_fan_state = fan.getState();
    if (current_fan_state == FAN_RUNNING || current_fan_state == FAN_FORCED_ON) {
        fan_run_time_ms += delta;
    }

    // Озонатор
    OzonatorState current_ozone_state = ozone.getState();
    if (current_ozone_state == OZONE_RUNNING) {
        ozone_run_time_ms += delta;
    }

    // Счетчик циклов озонатора (инкремент при успешном завершении)
    if (prev_ozone_state == OZONE_FORCED_VENT && current_ozone_state == OZONE_IDLE) {
        PersistentData data = eepromManager.getData();
        eepromManager.setOzoneCyclesCount(data.ozone_cycles_count + 1);
    }

    // Сохраняем текущие состояния и время для следующего цикла
    prev_fan_state = current_fan_state;
    prev_ozone_state = current_ozone_state;
    last_stats_update_time = now;
}

// --- Реализация функций ---
void updateStatistics() {
    PersistentData data = eepromManager.getData();

    // Обновляем счетчики времени работы, добавляя накопленное время (в секундах)
    eepromManager.setFanRunTime(data.fan_run_time_seconds + fan_run_time_ms / 1000);
    eepromManager.setOzoneRunTime(data.ozone_run_time_seconds + ozone_run_time_ms / 1000);

    // Сбрасываем накопленное время, т.к. оно уже учтено
    fan_run_time_ms = 0;
    ozone_run_time_ms = 0;

    // Обновляем счетчик WDT
    eepromManager.setWatchdogResets(wdt.getResetCount());
}

void checkSensors() {
    if (!bme_outside.status()) { system_error = true; lcd.displayError("BME280 fail"); }
    if (!htu_inside.status()) { system_error = true; lcd.displayError("HTU21D fail"); }
    if (!ds_inside.status()) { system_error = true; lcd.displayError("DS18B20 fail"); }
}

void readSensors() {
    bme_outside.read();
    htu_inside.read();
    ds_inside.read();
    filter.update(bme_outside, htu_inside, ds_inside);
}

void handleButtons() {
    static unsigned long lastDebounceTime = 0;
    static bool last_ok_state = HIGH, last_up_state = HIGH, last_down_state = HIGH;
    const int debounceDelay = 50;

    bool ok_reading = digitalRead(BUTTON_OK);
    bool up_reading = digitalRead(BUTTON_UP);
    bool down_reading = digitalRead(BUTTON_DOWN);

    if (millis() - lastDebounceTime > debounceDelay) {
        bool ok_pressed = (ok_reading == LOW && last_ok_state == HIGH);
        bool up_pressed = (up_reading == LOW && last_up_state == HIGH);
        bool down_pressed = (down_reading == LOW && last_down_state == HIGH);

        if (ok_pressed || up_pressed || down_pressed) {
            button_pressed_flag = true;
            // Теперь передаем дополнительные флаги состояния в обработчик меню
            menu.handleButtons(ok_pressed, up_pressed, down_pressed, system_error, lcd.isBacklightOn());
            lastDebounceTime = millis();
        }
    }

    last_ok_state = ok_reading;
    last_up_state = up_reading;
    last_down_state = down_reading;
}
