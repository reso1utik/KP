#pragma once
#include <math.h>
#include <stdio.h>

// Коды состояний технологического процесса (КТ2)
#define STATE_SENSOR_ERROR -1
#define STATE_NORMAL        1
#define STATE_WARNING       2
#define STATE_ALARM         3

// Проверка корректности входного показания X [0..100]
int is_valid_x(double x);

// Этап 1: Преобразование показания датчика Q(X) (Вариант 6)
double calculate_q(double x);

// Этап 2: Оперативный контроль границ и определение состояния
int check_control(double x, double q, double lcl, double ucl);

// Генерация тестового файла на N измерений
int generate_test_file(const char* filename, int count);

// Этап 3 и 4: Потоковая обработка файла и статистический анализ Q[1..27]
void process_stream(const char* filename, double q0, double lcl, double ucl, int verbose);
