#ifndef CONFIG_H
#define CONFIG_H

// Пины
#define FAN_PIN 2           // Пин для управления вентилятором
#define OZONE_PIN 3         // Пин для управления озонатором
#define BUTTON_OK 4         // Пин для кнопки OK
#define BUTTON_UP 5         // Пин для кнопки UP
#define BUTTON_DOWN 6       // Пин для кнопки DOWN
#define DS18B20_PIN 7       // Пин для датчика температуры DS18B20 (One-Wire)

// Таймеры
#define FAN_MIN_RUN_MS 180000     // Минимальное время работы вентилятора (3 мин)
#define FAN_MIN_INTERVAL_MS 300000 // Минимальный интервал "отдыха" (anti-bounce, 5 мин)

// Таймеры цикла озонатора
#define OZONE_RUN_MS 900000       // Время работы озонатора (15 мин)
#define OZONE_PAUSE_MS 7200000      // Время паузы после озонирования (2 часа)
#define OZONE_FORCED_VENT_MS 900000 // Время принудительной вентиляции после паузы (15 мин)

#define SENSOR_INTERVAL_MS 5000   // Интервал опроса датчиков (мс)
#define WDT_TIMEOUT_MS 8000       // Таймаут сторожевого таймера (мс)
#define BACKLIGHT_TIMEOUT_MS 60000 // Таймаут авто-выключения подсветки (60 сек)

// Пороги
#define AH_DELTA 0.8        // Дельта абс. влажности для включения вентилятора (г/м³)
#define AH_HYST 0.2         // Гистерезис для абсолютной влажности
#define MIN_T_INSIDE 2.0    // Минимальная температура внутри для работы вентилятора
#define MIN_T_OUTSIDE 0.0   // Минимальная температура снаружи для работы вентилятора

// Адрес дисплея
#define LCD_I2C_ADDR 0x27   // I2C адрес LCD дисплея
#define LCD_UPDATE_INTERVAL_MS 1000 // Интервал обновления LCD (мс)

// Настройки EEPROM
#define EEPROM_SAVE_INTERVAL_MS 1800000 // Интервал сохранения в EEPROM (30 мин)
#define EEPROM_RING_BUFFER_COPIES 16    // Количество копий в кольцевом буфере

#endif // CONFIG_H
