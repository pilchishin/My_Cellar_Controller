#ifndef LCD_H
#define LCD_H

#include <LiquidCrystal_I2C.h>
#include "../logic/fan.h"
#include "../logic/ozone.h"
#include "../sensors/filter.h"
#include "../core/config.h"

// Перечисление для экранов, отображаемых на дисплее
enum Screen {
    MAIN_SCREEN,     // Главный экран с основными параметрами
    STATS_SCREEN,    // Экран со статистикой/доп. параметрами
    STATUS_SCREEN    // Экран, показывающий состояние вентилятора и озонатора
};

class Lcd {
public:
    // Конструктор
    Lcd();

    // Инициализация дисплея
    void init();

    // Обновление информации на дисплее
    void update(FanState fanState, OzonatorState ozoneState, FilteredData &data, Screen currentScreen);

    // Отображение сообщения об ошибке
    void displayError(const char* message);

    // Включение/выключение подсветки
    void setBacklight(bool on);
    bool isBacklightOn();

private:
    LiquidCrystal_I2C lcd;
    bool backlight_on;

    // Приватные методы для отрисовки каждого экрана
    void drawMainScreen(FilteredData &data);
    void drawStatsScreen(FilteredData &data);
    void drawStatusScreen(FanState fanState, OzonatorState ozoneState);

    // Вспомогательный метод для форматирования и вывода данных
    void printLine(int line, const char* label, float value, const char* unit);
    const char* getFanStateString(FanState state);
    const char* getOzoneStateString(OzonatorState state);
};

#endif // LCD_H
