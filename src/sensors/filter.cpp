#include "filter.h"
#include <algorithm> // Для std::sort

// --- Конструктор ---
Filter::Filter() {
    is_initialized = false;
    window_index = 0;

    // Инициализируем буферы нулями
    for (int i = 0; i < MEDIAN_WINDOW_SIZE; ++i) {
        t_inside_window[i] = 0.0f;
        t_outside_window[i] = 0.0f;
        h_inside_window[i] = 0.0f;
        h_outside_window[i] = 0.0f;
        pressure_window[i] = 0.0f;
    }
}

// --- Публичные методы ---

// Обновление данных с датчиков и применение фильтров
void Filter::update(Bme &bme, Htu &htu, Ds18b20 &ds) {
    // 1. Получаем сырые данные с датчиков
    float raw_t_outside = bme.status() ? bme.temperature : data.t_outside; // Используем последнее хорошее значение при ошибке
    float raw_h_outside = bme.status() ? bme.humidity : data.h_outside;
    float raw_pressure = bme.status() ? bme.pressure : data.pressure;
    float raw_h_inside = htu.status() ? htu.humidity : data.h_inside;

    // --- Умное усреднение внутренней температуры ---
    float temp_sum = 0;
    int temp_count = 0;
    if (htu.status()) {
        temp_sum += htu.temperature;
        temp_count++;
    }
    if (ds.status()) {
        temp_sum += ds.temperature;
        temp_count++;
    }

    float raw_t_inside;
    if (temp_count > 0) {
        // Если работает хотя бы один датчик, считаем среднее по работающим
        raw_t_inside = temp_sum / temp_count;
    } else {
        // Если оба отказали, используем последнее известное хорошее значение
        raw_t_inside = data.t_inside;
    }

    // 2. Добавляем новые значения в окна для медианного фильтра
    addToWindow(t_inside_window, raw_t_inside);
    addToWindow(t_outside_window, raw_t_outside);
    addToWindow(h_inside_window, raw_h_inside);
    addToWindow(h_outside_window, raw_h_outside);
    addToWindow(pressure_window, raw_pressure);

    // Обновляем индекс окна
    window_index = (window_index + 1) % MEDIAN_WINDOW_SIZE;

    // 3. Получаем медианные значения
    float median_t_inside = getMedian(t_inside_window);
    float median_t_outside = getMedian(t_outside_window);
    float median_h_inside = getMedian(h_inside_window);
    float median_h_outside = getMedian(h_outside_window);
    float median_pressure = getMedian(pressure_window);

    // 4. Применяем EMA фильтр к медианным значениям
    if (!is_initialized) {
        // Первый запуск: инициализируем EMA значениями медианы
        ema_t_inside = median_t_inside;
        ema_t_outside = median_t_outside;
        ema_h_inside = median_h_inside;
        ema_h_outside = median_h_outside;
        ema_pressure = median_pressure;
        is_initialized = true;
    }

    data.t_inside = applyEMA(median_t_inside, ema_t_inside);
    data.t_outside = applyEMA(median_t_outside, ema_t_outside);
    data.h_inside = applyEMA(median_h_inside, ema_h_inside);
    data.h_outside = applyEMA(median_h_outside, ema_h_outside);
    data.pressure = applyEMA(median_pressure, ema_pressure);

    // 5. Рассчитываем абсолютную влажность
    data.ah_inside = calculateAbsoluteHumidity(data.t_inside, data.h_inside);
    data.ah_outside = calculateAbsoluteHumidity(data.t_outside, data.h_outside);
}

// Получение отфильтрованных данных
FilteredData Filter::getFilteredData() {
    return data;
}

// --- Приватные методы ---

// Добавление нового значения в скользящее окно
void Filter::addToWindow(float window[], float newValue) {
    window[window_index] = newValue;
}

// Получение медианы из окна
float Filter::getMedian(float window[]) {
    float temp_window[MEDIAN_WINDOW_SIZE];
    for (int i = 0; i < MEDIAN_WINDOW_SIZE; ++i) {
        temp_window[i] = window[i];
    }
    std::sort(temp_window, temp_window + MEDIAN_WINDOW_SIZE);
    return temp_window[MEDIAN_WINDOW_SIZE / 2];
}

// Применение EMA фильтра
float Filter::applyEMA(float currentValue, float &ema_previous) {
    ema_previous = (currentValue * EMA_ALPHA) + (ema_previous * (1.0f - EMA_ALPHA));
    return ema_previous;
}

// Расчет абсолютной влажности (г/м³)
float Filter::calculateAbsoluteHumidity(float temperature, float humidity) {
    // Формула Магнуса-Тетенса для давления насыщенного пара (в гПа/мбар)
    float saturation_vapor_pressure = 6.112f * exp((17.67f * temperature) / (temperature + 243.5f));
    // Парциальное давление водяного пара
    float partial_vapor_pressure = (humidity / 100.0f) * saturation_vapor_pressure;
    // Константа для водяного пара (R_v) в Дж/(кг*К)
    const float R_v = 461.5f;
    // Температура в Кельвинах
    float temp_kelvin = temperature + 273.15f;
    // Абсолютная влажность в кг/м³
    float ah_kg_m3 = (partial_vapor_pressure * 100.0f) / (R_v * temp_kelvin);
    // Переводим в г/м³
    return ah_kg_m3 * 1000.0f;
}
