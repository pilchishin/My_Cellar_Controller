#include "lcd.h"

// --- Конструктор ---
// Инициализируем объект lcd с I2C адресом и размерами (16 символов, 2 строки)
Lcd::Lcd() : lcd(LCD_I2C_ADDR, 16, 2) {
    backlight_on = true;
}

// --- Публичные методы ---

void Lcd::init() {
    lcd.init();      // Инициализация дисплея
    lcd.backlight(); // Включаем подсветку при старте
}

void Lcd::update(FanState fanState, OzonatorState ozoneState, FilteredData &data, Screen currentScreen) {
    lcd.clear(); // Очищаем экран перед каждым обновлением

    switch (currentScreen) {
        case MAIN_SCREEN:
            drawMainScreen(data);
            break;
        case STATS_SCREEN:
            drawStatsScreen(data);
            break;
        case STATUS_SCREEN:
            drawStatusScreen(fanState, ozoneState);
            break;
    }
}

void Lcd::setBacklight(bool on) {
    if (on) {
        lcd.backlight();
    } else {
        lcd.noBacklight();
    }
    backlight_on = on;
}

bool Lcd::isBacklightOn() {
    return backlight_on;
}

void Lcd::displayError(const char* message) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ERROR:");
    lcd.setCursor(0, 1);
    lcd.print(message);
}

// --- Приватные методы ---

void Lcd::drawMainScreen(FilteredData &data) {
    // Верхняя строка: "В: T H" (Внутри)
    printLine(0, "B:", data.t_inside, "C");
    lcd.setCursor(8, 0);
    lcd.print(data.h_inside, 1);
    lcd.print("%");

    // Нижняя строка: "С: T H" (Снаружи)
    printLine(1, "C:", data.t_outside, "C");
    lcd.setCursor(8, 1);
    lcd.print(data.h_outside, 1);
    lcd.print("%");
}

void Lcd::drawStatsScreen(FilteredData &data) {
    // Верхняя строка: "AH: вн вне" (Абсолютная влажность)
    printLine(0, "AHin:", data.ah_inside, "");
    lcd.setCursor(8, 0);
    lcd.print("out:");
    lcd.print(data.ah_outside, 1);

    // Нижняя строка: "P:____ гПа" (Давление)
    printLine(1, "P:", data.pressure, "hPa");
}

void Lcd::drawStatusScreen(FanState fanState, OzonatorState ozoneState) {
    // Верхняя строка: "Fan: [состояние]"
    lcd.setCursor(0, 0);
    lcd.print("Fan: ");
    lcd.print(getFanStateString(fanState));

    // Нижняя строка: "Ozone: [состояние]"
    lcd.setCursor(0, 1);
    lcd.print("Ozone: ");
    lcd.print(getOzoneStateString(ozoneState));
}

// Вспомогательный метод для форматированного вывода
void Lcd::printLine(int line, const char* label, float value, const char* unit) {
    char buffer[17];    // Буфер для итоговой строки
    char float_str[8];  // Временный буфер для float

    // Преобразуем float в строку (например, " -12.3")
    dtostrf(value, 4, 1, float_str);

    // Собираем итоговую строку, избегая чтения и записи в один и тот же буфер
    snprintf(buffer, sizeof(buffer), "%s%s %s", label, float_str, unit);

    lcd.setCursor(0, line);
    lcd.print(buffer);
}

// Преобразование состояний вентилятора в строку
const char* Lcd::getFanStateString(FanState state) {
    switch (state) {
        case FAN_IDLE: return "IDLE";
        case FAN_STARTING: return "STARTING";
        case FAN_RUNNING: return "RUNNING";
        case FAN_FORCED_ON: return "FORCED";
        case FAN_COOLDOWN: return "COOLDOWN";
        default: return "UNKNOWN";
    }
}

// Преобразование состояний озонатора в строку
const char* Lcd::getOzoneStateString(OzonatorState state) {
    switch (state) {
        case OZONE_IDLE: return "IDLE";
        case OZONE_WAIT_DARK: return "WAIT_DARK";
        case OZONE_RUNNING: return "RUNNING";
        case OZONE_PAUSE: return "PAUSE";
        case OZONE_FORCED_VENT: return "VENT";
        case OZONE_ABORTED: return "ABORTED";
        default: return "UNKNOWN";
    }
}
