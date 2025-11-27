#include "fan.h"
#include "ozone.h" // Для доступа к OzonatorState enum

Fan::Fan() {
    currentState = FAN_IDLE;
    isForced = false;
    stateChangeTimestamp = 0;
    lastStartTime = 0;
}

void Fan::init() {
    pinMode(FAN_PIN, OUTPUT);
    digitalWrite(FAN_PIN, LOW);
    enterState(FAN_IDLE, millis());
}

void Fan::evaluate(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm, unsigned long now) {
    // Эта функция является сердцем FSM. Она проверяет условия и изменяет состояния,
    // а также напрямую управляет физическим состоянием пина вентилятора.

    switch (currentState) {
        case FAN_IDLE:
            digitalWrite(FAN_PIN, LOW); // Пин выключен, вентилятор бездействует
            // Проверяем условия для запуска.
            if (areStartConditionsMet(data, ozonatorState, sensor_alarm, now)) {
                // Если условия выполнены, обновляем внутреннее состояние на "Запуск"
                enterState(FAN_STARTING, now);
            }
            break;

        case FAN_STARTING:
            digitalWrite(FAN_PIN, HIGH); // Пин включен, вентилятор начинает работу
            // Проверяем, не истекло ли минимальное время работы.
            if (now - stateChangeTimestamp >= FAN_MIN_RUN_MS) {
                // Обновляем внутреннее состояние на "Работает"
                enterState(FAN_RUNNING, now);
            }
            // Также проверяем условия останова. Если они возникли во время запуска, выключаемся.
            if (areStopConditionsMet(data, ozonatorState, sensor_alarm)) {
                // Обновляем внутреннее состояние на "Перезарядка"
                enterState(FAN_COOLDOWN, now);
            }
            break;

        case FAN_RUNNING:
            digitalWrite(FAN_PIN, HIGH); // Пин включен, вентилятор продолжает работать
            // Проверяем условия для останова.
            if (areStopConditionsMet(data, ozonatorState, sensor_alarm)) {
                // Если условия выполнены, обновляем внутреннее состояние на "Перезарядка"
                enterState(FAN_COOLDOWN, now);
            }
            break;

        case FAN_COOLDOWN:
            digitalWrite(FAN_PIN, LOW); // Пин выключен, вентилятор на "перезарядке"
            // Ждем истечения anti-bounce интервала.
            if (now - stateChangeTimestamp >= FAN_MIN_INTERVAL_MS) {
                // Обновляем внутреннее состояние на "Бездействие"
                enterState(FAN_IDLE, now);
            }
            break;

        case FAN_FORCED_ON:
            digitalWrite(FAN_PIN, HIGH); // Пин включен, вентилятор работает принудительно
            // В этом состоянии автоматика полностью игнорируется.
            // Выход из этого состояния возможен только через вызов setForced(false).
            break;
    }
}

void Fan::setForced(bool on) {
    if (on) {
        // --- Логика ВКЛЮЧЕНИЯ принудительного режима ---

        // Если уже включен принудительно, ничего не делаем.
        if (currentState == FAN_FORCED_ON) {
            return;
        }

        // В любом другом состоянии (`FAN_IDLE`, `FAN_RUNNING` и т.д.)
        // переводим FSM в состояние FAN_FORCED_ON.
        isForced = true;
        enterState(FAN_FORCED_ON, millis());

    } else {
        // --- Логика ВЫКЛЮЧЕНИЯ принудительного режима ---

        // Если принудительный режим не был активен, ничего не делаем.
        if (currentState != FAN_FORCED_ON) {
            return;
        }

        // Снимаем флаг.
        isForced = false;

        // Переводим FSM в состояние FAN_COOLDOWN. Это важно, чтобы
        // не было "дребезга", если автоматика тут же решит его включить,
        // и чтобы система выдержала минимальный интервал простоя.
        // Реле будет выключено автоматически методом enterState.
        enterState(FAN_COOLDOWN, millis());
    }
}

FanState Fan::getState() {
    return currentState;
}

void Fan::enterState(FanState newState, unsigned long now) {
    // Эта функция только обновляет внутренние переменные состояния FSM.
    // Управление физическим пином происходит в evaluate().
    currentState = newState;
    stateChangeTimestamp = now;

    // Обновляем специфичные для состояния переменные
    if (newState == FAN_STARTING) {
        lastStartTime = now; // Запоминаем время старта для логики anti-bounce
    }
}

// Проверка УСЛОВИЙ ВКЛЮЧЕНИЯ
bool Fan::areStartConditionsMet(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm, unsigned long now) {
    // 1. Проверка разницы абсолютной влажности (условие старта)
    bool ah_ok = (data.ah_inside - data.ah_outside) >= AH_DELTA;
    // 2. Проверка температур
    bool temp_ok = (data.t_inside >= MIN_T_INSIDE) && (data.t_outside >= MIN_T_OUTSIDE);
    // 3. Проверка отсутствия аварий датчиков
    bool alarm_ok = !sensor_alarm;
    // 4. Озонатор не должен быть в активной фазе или в паузе после нее
    bool ozone_ok = (ozonatorState != OZONE_RUNNING && ozonatorState != OZONE_PAUSE);
    // 5. Проверка времени с последнего старта (anti-bounce)
    bool cooldown_ok = (now - lastStartTime >= FAN_MIN_INTERVAL_MS);

    // Вентилятор можно запускать, только если ВСЕ условия выполнены
    return ah_ok && temp_ok && alarm_ok && ozone_ok && cooldown_ok;
}

// Проверка УСЛОВИЙ ВЫКЛЮЧЕНИЯ
bool Fan::areStopConditionsMet(FilteredData &data, OzonatorState ozonatorState, bool sensor_alarm) {
    // 1. Условие по гистерезису влажности
    bool ah_stop = (data.ah_inside - data.ah_outside) <= (AH_DELTA - AH_HYST);
    // 2. Условия по температуре
    bool temp_stop = (data.t_inside < MIN_T_INSIDE) || (data.t_outside < MIN_T_OUTSIDE);
    // 3. Активна авария датчиков
    bool alarm_stop = sensor_alarm;
    // 4. Озонатор перешел в активную фазу
    bool ozone_stop = (ozonatorState == OZONE_RUNNING);

    // Вентилятор нужно остановить, если выполнено ХОТЯ БЫ ОДНО из этих условий
    return ah_stop || temp_stop || alarm_stop || ozone_stop;
}
