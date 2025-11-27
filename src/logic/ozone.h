#ifndef OZONE_H
#define OZONE_H

#include <Arduino.h>
#include "../sensors/filter.h"
#include "../core/config.h"

// Предварительное объявление класса Fan и его состояний, чтобы избежать циклической зависимости
class Fan;
enum FanState;

// Перечисление состояний конечного автомата (FSM) для озонатора
enum OzonatorState {
    OZONE_IDLE,         // Озонатор выключен, ожидает ручного запуска
    OZONE_WAIT_DARK,    // Ожидание выключения подсветки LCD для начала работы
    OZONE_RUNNING,      // Озонатор работает (15 мин)
    OZONE_PAUSE,        // Пауза после озонирования (2 часа)
    OZONE_FORCED_VENT,  // Принудительная вентиляция после паузы (15 мин)
    OZONE_ABORTED       // Работа прервана (например, включением подсветки)
};

class Ozone {
public:
    Ozone();

    // Инициализация пина и начального состояния
    void init(Fan *fanController);

    // Основная логика FSM, вызывается в каждом цикле loop()
    void evaluate(FilteredData &data, bool lcd_backlight_on, bool button_pressed, bool sensor_alarm, unsigned long now);

    // Ручной запуск цикла озонирования
    void startManual(bool sensor_alarm, bool lcd_backlight_on);

    // Ручная остановка/прерывание цикла
    void stopManual();

    // Получение текущего состояния озонатора
    OzonatorState getState();

private:
    OzonatorState currentState;
    Fan *fan; // Указатель на объект вентилятора для управления им

    unsigned long stateChangeTimestamp; // Время последнего изменения состояния

    // Приватные методы для управления состояниями
    void enterState(OzonatorState newState, unsigned long now);
    bool areConditionsMet(FilteredData &data);
};

#endif // OZONE_H
