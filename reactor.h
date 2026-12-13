#ifndef REACTOR_H
#define REACTOR_H

#include <stdio.h>

/**
 * @brief Коды состояний технологического процесса (Вариант 6)
 */
typedef enum {
    STATE_SENSOR_ERROR = -1, /**< Сбой датчика (выход X за пределы 0..100%) */
    STATE_NORMAL = 1,        /**< Штатный режим (X в 55..75%, Q в допуске) */
    STATE_WARNING = 2,       /**< Предупреждение (X в 55..75%, но Q вне допуска) */
    STATE_ALARM = 3          /**< Тревога (выход X за пределы штатного режима 55..75%) */
} ProcessState;

/**
 * @brief Результат первого потокового прохода по измерениям
 */
typedef struct {
    int valid_count;   /**< Общее число корректных измерений */
    double subset_sum; /**< Сумма значений Q на интервале [1..K] */
    int actual_subset; /**< Фактическое число элементов в выборке (<= K) */
} StreamResult;

/**
 * @brief Проверяет попадание показания датчика X в физический диапазон [0..100]
 * @param x Показание концентрации продукта (%)
 * @return 1, если значение корректно, иначе 0
 */
int is_valid_x(double x);

/**
 * @brief Вычисляет индикатор технологического процесса Q(X) для Варианта 6
 * @param x Показание концентрации продукта (%)
 * @return Вычисленное значение Q или NAN при ошибке входного диапазона
 */
double calculate_q(double x);

/**
 * @brief Выполняет оперативный контроль границ и определяет состояние процесса
 * @param x Текущее показание концентрации (%)
 * @param q Текущее значение индикатора Q
 * @param lcl Нижняя граница допуска Q
 * @param ucl Верхняя граница допуска Q
 * @return Код состояния из перечисления ProcessState
 */
ProcessState check_control(double x, double q, double lcl, double ucl);

/**
 * @brief Генерирует тестовый файл с N измерениями датчика X (разделитель — точка)
 * @param filename Имя создаваемого файла
 * @param count Количество измерений N
 * @return 1 при успешном создании файла, иначе 0
 */
int generate_test_file(const char* filename, int count);

/**
 * @brief Читает из потока следующее корректное измерение X
 * @param fp Указатель на открытый входной поток (файл или stdin)
 * @param x Указатель для записи считанного значения X
 * @param reset_counter Флаг сброса внутреннего счетчика строк (1 — сбросить, 0 — продолжить)
 * @return 1 — считано валидное X; 0 — достигнут конец потока (EOF)
 */
int read_next_measurement(FILE* fp, double* x, int reset_counter);

/**
 * @brief Выводит одну строку таблицы измерений и состояний в stdout
 * @param step Порядковый номер корректного измерения
 * @param x Показание датчика (%)
 * @param q Значение индикатора Q(X)
 * @param state Текущий статус процесса
 */
void print_measurement_row(int step, double x, double q, ProcessState state);

/**
 * @brief Выполняет первый проход по потоку: расчет Q, контроль, вывод и подсчет суммы Q[1..K]
 * @param fp Указатель на входной поток
 * @param lcl Нижняя граница допуска
 * @param ucl Верхняя граница допуска
 * @param subset_limit Размер исследуемого интервала K (по умолчанию 27)
 * @return Структура StreamResult с итогами первого прохода
 */
StreamResult process_measurements(FILE* fp, double lcl, double ucl, int subset_limit);

/**
 * @brief Выполняет второй проход по потоку для подсчета элементов Q[1..K] строго выше среднего
 * @param fp Указатель на поток, перемотанный в начало
 * @param actual_subset Количество элементов в исследуемом интервале
 * @param mean Среднее арифметическое на интервале Q[1..K]
 * @return Количество значений Q строго выше среднего
 */
int compute_statistics(FILE* fp, int actual_subset, double mean);

/**
 * @brief Выводит итоговый блок статистического анализа в stdout
 * @param valid_count Всего обработано корректных измерений
 * @param actual_subset Размер проанализированного интервала
 * @param mean Среднее арифметическое Q
 * @param count_above Количество значений выше среднего (-1, если второй проход недоступен для stdin)
 */
void print_statistics(int valid_count, int actual_subset, double mean, int count_above);

/**
 * @brief Управляет открытием потока (файл или stdin) и запуском этапов обработки
 * @param filename Имя файла или "-" для прямого чтения из stdin
 * @param lcl Нижняя граница допуска
 * @param ucl Верхняя граница допуска
 * @param subset_limit Размер выборки для статистики (по умолчанию 27)
 */
void run_stream_processing(const char* filename, double lcl, double ucl, int subset_limit);

#endif /* REACTOR_H */
