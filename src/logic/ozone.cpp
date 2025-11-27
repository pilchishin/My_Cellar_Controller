#include "ozone.h"
#include "fan.h" // Подключаем полный заголовок Fan для доступа к его методам

Ozone::Ozone() {
    currentState = OZONE_IDLE;
    fan = nullptr;
    stateChangeTimestamp = 0;
}

void Ozone::init(Fan *fanController) {
    fan = fanController;
    pinMode(OZONE_PIN, OUTPUT);
    digitalWrite(OZONE_PIN, LOW);
    enterState(OZONE_IDLE, millis());
}

void Ozone::evaluate(FilteredData &data, bool lcd_backlight_on, bool button_pressed, bool sensor_alarm, unsigned long now) {
    // --- Условия прерывания цикла ---
    // Цикл прерывается, если он активен (любое состояние, кроме IDLE и ABORTED)
    // и выполняется одно из условий: включилась подсветка, нажата кнопка или произошла ошибка датчиков.
    bool should_abort = (currentState != OZONE_IDLE && currentState != OZONE_ABORTED) &&
                        (lcd_backlight_on || button_pressed || sensor_alarm);
    if (should_abort) {
        enterState(OZONE_ABORTED, now);
    }

    // --- Основная логика конечного автомата (FSM) ---
    switch (currentState) {
        case OZONE_IDLE:
            // Озонатор бездействует. Ожидает ручного запуска через startManual().
            break;

        case OZONE_WAIT_DARK:
            // Ожидание безопасных условий для старта.
            // Условия: подсветка выключена, нет ошибок, температура на улице в норме.
            if (!lcd_backlight_on && !sensor_alarm && areConditionsMet(data)) {
                enterState(OZONE_RUNNING, now);
            }
            break;

        case OZONE_RUNNING:
            // Идет процесс озонирования. Вентилятор принудительно выключен.
            // Проверяем, не истекло ли время работы.
            if (now - stateChangeTimestamp >= OZONE_RUN_MS) {
                enterState(OZONE_PAUSE, now);
            }
            break;

        case OZONE_PAUSE:
            // Пауза после озонирования. Вентилятор может работать вручную, но не автоматически.
            // Проверяем, не истекло ли время паузы.
            if (now - stateChangeTimestamp >= OZONE_PAUSE_MS) {
                enterState(OZONE_FORCED_VENT, now);
            }
            break;

        case OZONE_FORCED_VENT:
            // Принудительное проветривание после паузы.
            // Вентилятор работает, игнорируя влажность, но проверяя температуру и ошибки.
            if (!areConditionsMet(data) || sensor_alarm) {
                // Если условия для проветривания перестали выполняться (например, мороз),
                // останавливаем вентилятор, но остаемся в этом состоянии, пока таймер не истечет.
                if (fan->getState() == FAN_FORCED_ON) {
                    fan->setForced(false);
                }
            } else {
                // Если условия в норме, убеждаемся, что вентилятор включен.
                if (fan->getState() != FAN_FORCED_ON) {
                    fan->setForced(true);
                }
            }

            // Проверяем, не истекло ли время проветривания.
            if (now - stateChangeTimestamp >= OZONE_FORCED_VENT_MS) {
                // Цикл успешно завершен.
                enterState(OZONE_IDLE, now);
            }
            break;

        case OZONE_ABORTED:
            // Цикл был прерван. Вентилятор работает на проветривание, если нужно.
            // В этом состоянии остаемся до ручного сброса через stopManual().
            break;
    }
}

void Ozone::startManual(bool sensor_alarm, bool lcd_backlight_on) {
    // --- Логика ручного ЗАПУСКА цикла озонирования ---
    // Выполняем ряд проверок перед запуском.

    // 1. Запустить можно только из состояния покоя.
    if (currentState != OZONE_IDLE) {
        return;
    }

    // 2. Нельзя запускать, если есть авария датчиков.
    if (sensor_alarm) {
        return;
    }

    // 3. Нельзя запускать, если включена подсветка (пользователь в меню).
    if (lcd_backlight_on) {
        return;
    }

    // 4. Нельзя запускать, если вентилятор работает в принудительном режиме.
    // Сначала нужно выключить вентилятор вручную.
    if (fan->getState() == FAN_FORCED_ON) {
        return;
    }

    // Если все проверки пройдены, переходим в состояние ожидания.
    // Основная FSM в `evaluate()` сама начнет работу, когда подсветка погаснет.
    enterState(OZONE_WAIT_DARK, millis());
}

void Ozone::stopManual() {
    // --- Логика ручной ОСТАНОВКИ/СБРОСА цикла озонирования ---

    switch (currentState) {
        case OZONE_IDLE:
            // Если и так ничего не происходит, то и делать нечего.
            break;

        case OZONE_ABORTED:
            // Если система уже в состоянии "Аварийно остановлен",
            // это нажатие сбрасывает состояние в исходное (IDLE).
            // Пользователь как бы подтверждает, что он увидел проблему.
            enterState(OZONE_IDLE, millis());
            break;

        default:
            // Во всех остальных активных состояниях (WAIT_DARK, RUNNING, PAUSE, FORCED_VENT)
            // это нажатие немедленно прерывает цикл и переводит FSM в состояние "Аварийно остановлен".
            // Логика в enterState и evaluate() позаботится о том, чтобы выключить озонатор
            // и включить проветривание, если это необходимо.
            enterState(OZONE_ABORTED, millis());
            break;
    }
}

OzonatorState Ozone::getState() {
    return currentState;
}

void Ozone::enterState(OzonatorState newState, unsigned long now) {
    OzonatorState previousState = currentState;
    currentState = newState;
    stateChangeTimestamp = now;

    // --- Управление оборудованием при смене состояния ---
    digitalWrite(OZONE_PIN, LOW); // По умолчанию озонатор всегда выключается

    // Выключаем принудительную вентиляцию, если она была включена этим модулем
    if (previousState == OZONE_FORCED_VENT || (previousState == OZONE_RUNNING && newState == OZONE_ABORTED)) {
        if (fan->getState() == FAN_FORCED_ON) {
            fan->setForced(false);
        }
    }

    switch (newState) {
        case OZONE_RUNNING:
            // Перед запуском озонатора принудительно выключаем вентилятор, если он работал.
            if (fan->getState() != FAN_IDLE) {
                fan->setForced(false);
            }
            digitalWrite(OZONE_PIN, HIGH); // Включаем озонатор
            break;

        case OZONE_FORCED_VENT:
            fan->setForced(true); // Включаем принудительную вентиляцию
            break;

        case OZONE_ABORTED:
            // Если цикл прерван во время озонирования, нужно обязательно проветрить.
            if (previousState == OZONE_RUNNING) {
                fan->setForced(true);
            }
            break;

        default:
            // Для OZONE_IDLE, OZONE_WAIT_DARK, OZONE_PAUSE ничего включать не нужно.
            break;
    }
}

bool Ozone::areConditionsMet(FilteredData &data) {
    // Для работы озонатора и для последующего проветривания
    // температура на улице должна быть не ниже пороговой.
    return data.t_outside >= MIN_T_OUTSIDE;
}
