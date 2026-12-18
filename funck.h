#ifndef FUNCK_H
#define FUNCK_H

#include <stdio.h>
#include <math.h>

/** @name Коды состояний технологического процесса */
/** @{ */
#define STATE_SENSOR_ERROR -1 /**< Сбой датчика: выход X за физический диапазон [0..100] */
#define STATE_NORMAL        1 /**< Штатный режим: X и Q в пределах нормы */
#define STATE_WARNING       2 /**< Предупреждение: Q вышло за допуск Q0 +- 5% при штатном X */
#define STATE_ALARM         3 /**< Авария: выход концентрации X за пределы [55..75] % */
/** @} */

int is_valid_x(double x);
double calculate_q(double x);
int check_control(double x, double q, double lcl, double ucl);
int generate_test_file(const char* filename, int count);
void print_state_row(int step, double x, double q, int state);
int count_above_mean_stream(FILE* fp, int subset_limit, double mean);
void print_statistics(int actual_subset, int valid_count, double mean, int count_above);

/**
 * @brief Выполняет потоковое чтение, оперативный контроль и статистический анализ данных датчика.
 * @param filename Имя входного файла или "-" для чтения из стандартного потока ввода (stdin).
 * @param q0 Номинальное значение индикатора Q0.
 * @param lcl Нижняя граница допуска.
 * @param ucl Верхняя граница допуска.
 * @param subset_limit Размер выборки для расчета статистики (по Варианту 6 — 27).
 */
void process_stream(const char* filename, double q0, double lcl, double ucl, int subset_limit);

#endif /* FUNCK_H */
