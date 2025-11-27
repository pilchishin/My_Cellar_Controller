#ifndef MENU_H
#define MENU_H

#include <Arduino.h>
#include "lcd.h"
#include "../logic/fan.h"
#include "../logic/ozone.h"
#include "../core/config.h"

class Menu {
public:
    // Конструктор
    Menu();

    // Инициализация. Передаем указатели на объекты, которыми будем управлять
    void init(Lcd* lcd, Fan* fan, Ozone* ozone);

    // Обработка нажатий кнопок
    void handleButtons(bool ok_pressed, bool up_pressed, bool down_pressed, bool sensor_alarm, bool lcd_backlight_on);

    // Обновление состояния меню (например, таймер подсветки)
    void update(unsigned long now);

    // Получение текущего экрана для отображения в main.ino
    Screen getCurrentScreen();

private:
    Lcd* lcd;
    Fan* fan;
    Ozone* ozone;

    Screen currentScreen;

    unsigned long lastButtonPressTimestamp; // Время последнего нажатия для таймера подсветки

    // Приватные методы для обработки действий
    void processOkPress(bool sensor_alarm, bool lcd_backlight_on);
    void processUpPress();
    void processDownPress();
};

#endif // MENU_H
