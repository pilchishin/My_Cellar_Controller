#include "menu.h"

// --- Конструктор ---
Menu::Menu() {
    lcd = nullptr;
    fan = nullptr;
    ozone = nullptr;
    currentScreen = MAIN_SCREEN;
    lastButtonPressTimestamp = 0;
}

// --- Публичные методы ---

void Menu::init(Lcd* lcd_ptr, Fan* fan_ptr, Ozone* ozone_ptr) {
    lcd = lcd_ptr;
    fan = fan_ptr;
    ozone = ozone_ptr;
}

void Menu::handleButtons(bool ok_pressed, bool up_pressed, bool down_pressed, bool sensor_alarm, bool lcd_backlight_on) {
    // Если любая кнопка нажата, включаем подсветку и сбрасываем таймер
    if (ok_pressed || up_pressed || down_pressed) {
        lcd->setBacklight(true);
        lastButtonPressTimestamp = millis();
    }

    // Обрабатываем конкретную кнопку
    if (ok_pressed) {
        processOkPress(sensor_alarm, lcd_backlight_on);
    }
    if (up_pressed) {
        processUpPress();
    }
    if (down_pressed) {
        processDownPress();
    }
}

void Menu::update(unsigned long now) {
    // Проверяем таймер авто-выключения подсветки
    if (lcd->isBacklightOn() && (now - lastButtonPressTimestamp > BACKLIGHT_TIMEOUT_MS)) {
        lcd->setBacklight(false);
    }
}

Screen Menu::getCurrentScreen() {
    return currentScreen;
}

// --- Приватные методы ---

// OK: Выполняет действие в зависимости от экрана
void Menu::processOkPress(bool sensor_alarm, bool lcd_backlight_on) {
    // На экране статуса (где ручное управление) кнопка OK запускает/останавливает озонатор
    if (currentScreen == STATUS_SCREEN) {
        if (ozone->getState() == OZONE_IDLE) {
            // Передаем флаги в метод startManual для проверки предусловий
            ozone->startManual(sensor_alarm, lcd_backlight_on);
        } else {
            ozone->stopManual();
        }
    }
    // На других экранах может быть другая логика (например, вход в подменю)
}

// UP: Переключает экраны "вверх" или включает вентилятор
void Menu::processUpPress() {
    // На экране статуса кнопка UP включает/выключает принудительную вентиляцию
    if (currentScreen == STATUS_SCREEN) {
        if (fan->getState() == FAN_FORCED_ON) {
            fan->setForced(false);
        } else {
            fan->setForced(true);
        }
        return; // Выходим, чтобы не переключать экран
    }

    // Переключение экранов
    switch (currentScreen) {
        case MAIN_SCREEN:
            currentScreen = STATUS_SCREEN;
            break;
        case STATS_SCREEN:
            currentScreen = MAIN_SCREEN;
            break;
        case STATUS_SCREEN:
            currentScreen = STATS_SCREEN;
            break;
    }
}

// DOWN: Переключает экраны "вниз"
void Menu::processDownPress() {
    // На экране статуса кнопка DOWN ничего не делает (пока)
    if (currentScreen == STATUS_SCREEN) {
        return;
    }

    // Переключение экранов
    switch (currentScreen) {
        case MAIN_SCREEN:
            currentScreen = STATS_SCREEN;
            break;
        case STATS_SCREEN:
            currentScreen = STATUS_SCREEN;
            break;
        case STATUS_SCREEN:
            currentScreen = MAIN_SCREEN;
            break;
    }
}
