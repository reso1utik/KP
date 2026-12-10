#ifndef FUNCK_H
#define FUNCK_H


#include <stdio.h>

/**
 * @brief Коды состояний технологического процесса (Вариант 6)
 */
typedef enum {
    STATE_SENSOR_ERROR = -1, /**< Сбой датчика (выход X за пределы 0..100%) */
    STATE_NORMAL = 1, /**< Штатный режим (X в 55..75%, Q в допуске) */
    STATE_WARNING = 2, /**< Предупреждение (X в 55..75%, но Q вне допуска) */
    STATE_ALARM = 3  /**< Тревога (выход X за пределы штатного режима 55..75%) */
} ProcessState;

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
 * @brief Генерирует тестовый файл с N измерениями датчика X
 * @param filename Имя создаваемого файла
 * @param count Количество измерений N
 * @return 1 при успешном создании файла, иначе 0
 */
int generate_test_file(const char* filename, int count);

/**
 * @brief Читает из потока следующее корректное измерение X
 * @param fp Указатель на открытый входной поток (файл или stdin)
 * @param x Указатель для записи считанного значения X
 * @param line_num Указатель на счетчик прочитанных строк файла
 * @return 1 — считано валидное X; 0 — достигнут конец потока (EOF)
 */
int read_next_measurement(FILE* fp, double* x, int* line_num);

/**
 * @brief Выводит одну строку таблицы состояний в stdout
 * @param step Порядковый номер корректного измерения
 * @param x Показание датчика (%)
 * @param q Значение индикатора Q(X)
 * @param state Текущий статус процесса
 */
void print_state_row(int step, double x, double q, ProcessState state);

/**
 * @brief Выполняет первый проход по потоку: расчет Q, контроль, полный вывод и подсчет суммы Q[1..K]
 * @param fp Указатель на входной поток
 * @param lcl Нижняя граница допуска
 * @param ucl Верхняя граница допуска
 * @param subset_limit Размер исследуемого интервала K (по умолчанию 27)
 * @param valid_count Указатель для возврата общего числа корректных измерений
 * @param subset_sum Указатель для возврата суммы значений Q на интервале [1..K]
 * @param actual_subset Указатель для возврата фактического числа элементов в выборке (<= K)
 */
void process_measurements(FILE* fp, double lcl, double ucl, int subset_limit,
    int* valid_count, double* subset_sum, int* actual_subset);

/**
 * @brief Выполняет второй проход по потоку для подсчета элементов Q[1..K] строго выше среднего
 * @param fp Указатель на поток, перемотанный в начало
 * @param actual_subset Количество элементов в исследуемом интервале
 * @param mean Среднее арифметическое на интервале Q[1..K]
 * @param count_above Указатель для возврата количества элементов строго выше среднего
 * @param percentage Указатель для возврата процентной доли элементов выше среднего
 */
void compute_statistics(FILE* fp, int actual_subset, double mean,
    int* count_above, double* percentage);

/**
 * @brief Выводит итоговый блок статистического анализа в stdout
 * @param valid_count Всего обработано корректных измерений
 * @param actual_subset Размер проанализированного интервала
 * @param mean Среднее арифметическое Q
 * @param count_above Количество значений строго выше среднего
 * @param percentage Доля значений выше среднего (%)
 */
void print_statistics(int valid_count, int actual_subset, double mean,
    int count_above, double percentage);

/**
 * @brief Управляет открытием потока (файл или stdin) и запуском этапов обработки
 * @param filename Имя файла или "-" для чтения из stdin
 * @param lcl Нижняя граница допуска
 * @param ucl Верхняя граница допуска
 * @param subset_limit Размер выборки для статистики (по умолчанию 27)
 */
void run_stream_processing(const char* filename, double lcl, double ucl,
    int subset_limit);

#endif /* FUNCK_H */
