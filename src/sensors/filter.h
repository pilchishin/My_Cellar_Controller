#ifndef FILTER_H
#define FILTER_H

#include "bme.h"
#include "htu.h"
#include "ds18b20.h"
#include <Arduino.h>

// Структура для хранения отфильтрованных и рассчитанных данных
struct FilteredData {
    float t_inside;      // Температура внутри (DS18B20 + HTU усредненное)
    float t_outside;     // Температура снаружи (BME280)
    float h_inside;      // Влажность внутри (HTU21D)
    float h_outside;     // Влажность снаружи (BME280)
    float pressure;      // Давление (BME280)
    float ah_inside;     // Абсолютная влажность внутри (г/м³)
    float ah_outside;    // Абсолютная влажность снаружи (г/м³)
};

class Filter {
public:
    Filter();

    // Обновляет данные с датчиков, применяет фильтры и расчеты
    void update(Bme &bme, Htu &htu, Ds18b20 &ds);

    // Возвращает структуру с последними отфильтрованными данными
    FilteredData getFilteredData();

private:
    FilteredData data;

    // --- Параметры фильтров ---
    static const int MEDIAN_WINDOW_SIZE = 3;
    static constexpr float EMA_ALPHA = 0.2f;

    // --- Буферы для медианного фильтра ---
    float t_inside_window[MEDIAN_WINDOW_SIZE];
    float t_outside_window[MEDIAN_WINDOW_SIZE];
    float h_inside_window[MEDIAN_WINDOW_SIZE];
    float h_outside_window[MEDIAN_WINDOW_SIZE];
    float pressure_window[MEDIAN_WINDOW_SIZE];
    int window_index;

    // --- Предыдущие значения для EMA фильтра ---
    float ema_t_inside;
    float ema_t_outside;
    float ema_h_inside;
    float ema_h_outside;
    float ema_pressure;

    bool is_initialized; // Флаг для первой инициализации EMA

    // --- Приватные методы ---
    void addToWindow(float window[], float newValue);
    float getMedian(float window[]);
    float applyEMA(float currentValue, float &ema_previous);
    float calculateAbsoluteHumidity(float temperature, float humidity);
};

#endif // FILTER_H
