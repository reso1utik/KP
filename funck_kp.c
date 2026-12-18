#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "funck.h"

/**
 * @brief Проверяет, попадает ли показание датчика X в физический диапазон [0..100] %.
 * @param x Показание концентрации продукта (%).
 * @return 1, если значение корректно; 0 — при сбое датчика.
 */
int is_valid_x(double x) {
    return (x >= 0.0 && x <= 100.0);
}

/**
 * @brief Вычисляет технологический индикатор Q(X) по кусочно-заданной функции (Вариант 6).
 * @param x Текущее показание концентрации продукта (%).
 * @return Вычисленное значение Q(X) или NAN при выходе X за область определения.
 */
double calculate_q(double x) {
    if (!is_valid_x(x)) {
        return NAN;
    }
    if (x < 55.0) {
        return ((x - 55.0) / 2.0) + 20.0;
    }
    else if (fabs(x - 55.0) < 1e-6) {
        return 49.59;
    }
    else if (x <= 75.0) {
        return 4.0 * log(x - 65.0 + 10.0) + 40.0;
    }
    else {
        return 3.0 * sqrt(x - 75.0 + 1.0) + 65.0;
    }
}

/**
 * @brief Определяет статус технологического процесса на текущем шаге.
 * @param x Текущее показание концентрации (%).
 * @param q Вычисленное значение индикатора Q(X).
 * @param lcl Нижняя граница допуска Q.
 * @param ucl Верхняя граница допуска Q.
 * @return Код состояния процесса (STATE_SENSOR_ERROR, STATE_ALARM, STATE_WARNING, STATE_NORMAL).
 */
int check_control(double x, double q, double lcl, double ucl) {
    if (!is_valid_x(x) || isnan(q)) {
        return STATE_SENSOR_ERROR;
    }
    if (x < 55.0 || x > 75.0) {
        return STATE_ALARM;
    }
    if (q < lcl || q > ucl) {
        return STATE_WARNING;
    }
    return STATE_NORMAL;
}

/**
 * @brief Генерирует тестовый входной файл с набором штатных и аварийных сценариев.
 * @param filename Имя создаваемого файла.
 * @param count Количество генерируемых записей.
 * @return 1 при успешном создании файла; 0 при ошибке записи.
 */
int generate_test_file(const char* filename, int count) {
    FILE* fp = fopen(filename, "w");
    int i;
    double x;

    if (!fp) {
        fprintf(stderr, "[ОШИБКА] Не удалось создать тестовый файл '%s'.\n", filename);
        return 0;
    }

    for (i = 0; i < count; i++) {
        x = 0.0;
        if (i == 0) {
            x = 55.00;
        }
        else if (i < 15) {
            x = 55.2 + (i * 0.15);
        }
        else if (i < 27) {
            x = 62.0 + (i * 0.4);
        }
        else if (i < 45) {
            x = 48.0 - (i * 0.2);
        }
        else {
            x = 74.0 + (i * 0.15);
        }
        fprintf(fp, "%.2f\n", x);
    }

    fclose(fp);
    return 1;
}

/**
 * @brief Выводит одну строку таблицы состояний в стандартный поток вывода (stdout).
 * @param step Порядковый номер корректного измерения.
 * @param x Показание датчика X (%).
 * @param q Вычисленный индикатор Q(X).
 * @param state Код состояния процесса.
 */
void print_state_row(int step, double x, double q, int state) {
    const char* state_str = "НЕИЗВЕСТНО";

    if (state == STATE_NORMAL) {
        state_str = "НОРМА";
    }
    else if (state == STATE_WARNING) {
        state_str = "ПРЕДУПРЕЖДЕНИЕ";
    }
    else if (state == STATE_ALARM) {
        state_str = "ТРЕВОГА (ОТКЛОНЕНИЕ)";
    }

    printf("%-5d | %-10.2f | %-10.4f | %-22s\n", step, x, q, state_str);
}

/**
 * @brief Выполняет второй проход по потоку для подсчета количества значений строго выше среднего.
 * @param fp Открытый файловый поток (должен поддерживать перемотку rewind).
 * @param subset_limit Размер исследуемого интервала Q[1..N].
 * @param mean Ранее вычисленное среднее арифметическое на интервале.
 * @return Количество измерений на интервале, строго превышающих mean.
 */
int count_above_mean_stream(FILE* fp, int subset_limit, double mean) {
    char line[128];
    char* endptr = NULL;
    double x = 0.0;
    double q = 0.0;
    int valid_count = 0;
    int count_above = 0;

    rewind(fp);

    while (fgets(line, sizeof(line), fp) != NULL && valid_count < subset_limit) {
        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }
        x = strtod(line, &endptr);
        while (isspace((unsigned char)*endptr)) {
            endptr++;
        }
        if (endptr == line || *endptr != '\0' || !is_valid_x(x)) {
            continue;
        }

        q = calculate_q(x);
        if (q > mean) {
            count_above++;
        }
        valid_count++;
    }

    return count_above;
}

/**
 * @brief Выводит итоговые статистические показатели в stdout.
 * @param actual_subset Фактическое количество элементов в выборке.
 * @param valid_count Общее количество обработанных корректных записей.
 * @param mean Среднее арифметическое Q на интервале.
 * @param count_above Количество элементов строго выше среднего.
 */
void print_statistics(int actual_subset, int valid_count, double mean, int count_above) {
    double percentage = ((double)count_above / actual_subset) * 100.0;

    printf("\n[СОСТОЯНИЕ: КОНЕЦ ПОТОКА (ОСТАНОВ)]\n");
    printf("Обработано корректных измерений: %d\n", valid_count);
    printf("\n================ РЕЗУЛЬТАТЫ СТАТИСТИКИ ================\n");
    printf("Интервал анализа: Q[1 .. %d]\n", actual_subset);
    printf("1. Среднее арифметическое Q: %.4f\n", mean);
    printf("2. Количество значений строго ВЫШЕ среднего: %d\n", count_above);
    printf("3. Доля значений выше среднего: %.2f %%\n", percentage);
    printf("========================================================\n");
}

/**
 * @brief Выполняет потоковое чтение, оперативный контроль и статистический анализ данных датчика.
 * @param filename Имя входного файла или "-" для чтения из стандартного потока ввода (stdin).
 * @param q0 Номинальное значение индикатора Q0.
 * @param lcl Нижняя граница допуска.
 * @param ucl Верхняя граница допуска.
 * @param subset_limit Размер выборки для расчета статистики (по умолчанию 27).
 */
void process_stream(const char* filename, double q0, double lcl, double ucl, int subset_limit) {
    FILE* fp = NULL;
    int is_stdin = 0;
    int valid_count = 0;
    int line_num = 0;
    int actual_subset = 0;
    int count_above = 0;
    int state = 0;
    double subset_sum = 0.0;
    double mean = 0.0;
    double x = 0.0;
    double q = 0.0;
    char line[128];
    char* endptr = NULL;

    (void)q0;

    if (filename == NULL || strcmp(filename, "-") == 0) {
        fp = stdin;
        is_stdin = 1;
    }
    else {
        fp = fopen(filename, "r");
        if (!fp) {
            fprintf(stderr, "[ОШИБКА] Не удалось открыть входной файл '%s'.\n", filename);
            return;
        }
    }

    printf("\n[СОСТОЯНИЕ: ПОТОКОВАЯ ОБРАБОТКА]\n");
    printf("%-5s | %-10s | %-10s | %-22s\n", "Шаг", "X (%)", "Q(X)", "Статус процесса");
    printf("-----------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_num++;

        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }

        x = strtod(line, &endptr);
        while (isspace((unsigned char)*endptr)) {
            endptr++;
        }

        if (endptr == line || *endptr != '\0') {
            fprintf(stderr, "[ОШИБКА ЗАПИСИ] Строка %d: некорректный формат числа.\n", line_num);
            continue;
        }

        if (!is_valid_x(x)) {
            fprintf(stderr, "[СБОЙ ДАТЧИКА] Строка %d: значение X = %.2f вне диапазона [0..100].\n", line_num, x);
            continue;
        }

        q = calculate_q(x);
        state = check_control(x, q, lcl, ucl);

        if (valid_count < subset_limit) {
            subset_sum += q;
        }
        valid_count++;

        print_state_row(valid_count, x, q, state);
    }

    if (valid_count == 0) {
        fprintf(stderr, "\n[ОШИБКА] Поток '%s' пуст или не содержит корректных измерений.\n",
            is_stdin ? "stdin" : filename);
        if (!is_stdin) {
            fclose(fp);
        }
        return;
    }

    actual_subset = (valid_count < subset_limit) ? valid_count : subset_limit;
    mean = subset_sum / actual_subset;

    if (!is_stdin) {
        count_above = count_above_mean_stream(fp, actual_subset, mean);
        fclose(fp);
    }
    else {
        fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Поток stdin не поддерживает повторный проход (rewind) для подсчета значений выше среднего.\n");
        count_above = 0;
    }

    print_statistics(actual_subset, valid_count, mean, count_above);
}
