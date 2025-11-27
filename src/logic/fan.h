#ifndef FAN_H
#define FAN_H

#include <Arduino.h>
#include "../sensors/filter.h"
#include "../core/config.h"

// Предварительное объявление состояний озонатора
enum OzonatorState;

// Перечисление состояний конечного автомата (FSM) для вентилятора
enum FanState {
    FAN_IDLE,       // Вентилятор выключен, ожидает условий для включения
    FAN_STARTING,   // Вентилятор готовится к запуску (может быть задержка)
    FAN_RUNNING,    // Вентилятор работает в автоматическом режиме
    FAN_FORCED_ON,  // Вентилятор включен принудительно пользователем
    FAN_COOLDOWN    // Вентилятор выключен, ожидает истечения интервала anti-bounce
};

class Fan {
public:
    Fan();

    // Инициализация пина и начального состояния
    void init();

    // Основная логика FSM, вызывается в каждом цикле loop()
    void evaluate(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm, unsigned long now);

    // Установка режима принудительной работы
    void setForced(bool on);

    // Получение текущего состояния вентилятора
    FanState getState();

private:
    FanState currentState; // Текущее состояние FSM
    bool isForced;         // Флаг принудительного включения

    unsigned long stateChangeTimestamp; // Время последнего изменения состояния (для таймеров)
    unsigned long lastStartTime;        // Время последнего старта (для anti-bounce)

    // Приватные методы для управления состояниями
    void enterState(FanState newState, unsigned long now);
    bool areStartConditionsMet(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm, unsigned long now);
    bool areStopConditionsMet(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm);
};

#endif // FAN_H
