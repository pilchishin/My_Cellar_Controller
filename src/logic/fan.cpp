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
    switch (currentState) {
        case FAN_IDLE:
            // Вентилятор бездействует. Проверяем условия для запуска.
            if (areStartConditionsMet(data, ozonatorState, sensor_alarm, now)) {
                enterState(FAN_STARTING, now);
            }
            break;

        case FAN_STARTING:
            // Вентилятор в процессе запуска. Ждем истечения минимального времени работы.
            if (now - stateChangeTimestamp >= FAN_MIN_RUN_MS) {
                // Минимальное время прошло, переходим в полноценный рабочий режим.
                enterState(FAN_RUNNING, now);
            }
            // Также проверяем условия останова. Если они возникли во время запуска, выключаемся.
            if (areStopConditionsMet(data, ozonatorState, sensor_alarm)) {
                enterState(FAN_COOLDOWN, now);
            }
            break;

        case FAN_RUNNING:
            // Вентилятор работает. Проверяем условия для останова.
            if (areStopConditionsMet(data, ozonatorState, sensor_alarm)) {
                enterState(FAN_COOLDOWN, now);
            }
            break;

        case FAN_COOLDOWN:
            // Вентилятор на "перезарядке". Ждем истечения anti-bounce интервала.
            // После этого можно будет снова проверять условия на включение.
            if (now - stateChangeTimestamp >= FAN_MIN_INTERVAL_MS) {
                enterState(FAN_IDLE, now);
            }
            break;

        case FAN_FORCED_ON:
            // Вентилятор включен принудительно. Он будет работать, пока его не выключат вручную.
            // Автоматика в этом состоянии не работает.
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
    // Устанавливаем новое состояние и временную метку
    currentState = newState;
    stateChangeTimestamp = now;

    // Управляем пином и обновляем переменные состояния
    switch (newState) {
        case FAN_IDLE:
        case FAN_COOLDOWN:
            digitalWrite(FAN_PIN, LOW); // Выключаем вентилятор
            break;
        case FAN_STARTING:
            digitalWrite(FAN_PIN, HIGH); // Включаем вентилятор
            lastStartTime = now; // Запоминаем время старта для anti-bounce
            break;
        case FAN_RUNNING:
            // Вентилятор уже работает, ничего не меняем
            break;
        case FAN_FORCED_ON:
            digitalWrite(FAN_PIN, HIGH); // Включаем вентилятор
            break;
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
