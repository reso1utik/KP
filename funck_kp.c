#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "funck.h"

/**
 * @brief Проверяет попадание показания датчика X в диапазон [0..100]
 */
int is_valid_x(double x) {
    return (x >= 0.0 && x <= 100.0);
}

/**
 * @brief Вычисляет значение индикатора Q(X) по кусочной функции Варианта 6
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
 * @brief Определяет статус технологического процесса по значениям X и Q
 */
ProcessState check_control(double x, double q, double lcl, double ucl) {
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
 * @brief Генерирует текстовый файл с имитацией показаний датчика X
 */
int generate_test_file(const char* filename, int count) {
    FILE* fp = NULL;
    int i = 0;
    double x = 0.0;

    fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "[ОШИБКА] Не удалось открыть файл '%s' для записи.\n", filename);
        return 0;
    }

    for (i = 0; i < count; i++) {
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
 * @brief Считывает и валидирует очередную запись X из входного потока
 */
int read_next_measurement(FILE* fp, double* x, int* line_num) {
    char line[128];
    char* endptr = NULL;
    double val = 0.0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        (*line_num)++;

        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }

        val = strtod(line, &endptr);

        if (endptr == line) {
            fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректная запись в строке %d: пропуск.\n", *line_num);
            continue;
        }

        if (!is_valid_x(val)) {
            fprintf(stderr, "[СБОЙ ДАТЧИКА] Значение X = %.2f (стр. %d) вне диапазона [0..100]: пропуск.\n",
                val, *line_num);
            continue;
        }

        *x = val;
        return 1;
    }

    return 0;
}

/**
 * @brief Форматирует и печатает строку состояния в стандартный вывод stdout
 */
void print_state_row(int step, double x, double q, ProcessState state) {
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
 * @brief Первый потоковый проход: вычисление Q, онлайн-контроль, вывод каждой строки и накопление суммы Q[1..K]
 */
void process_measurements(FILE* fp, double lcl, double ucl, int subset_limit,
    int* valid_count, double* subset_sum, int* actual_subset) {
    double x = 0.0;
    double q = 0.0;
    int line_num = 0;
    ProcessState state = STATE_NORMAL;

    *valid_count = 0;
    *subset_sum = 0.0;
    *actual_subset = 0;

    printf("\n[СОСТОЯНИЕ: ПОТОКОВАЯ ОБРАБОТКА]\n");
    printf("%-5s | %-10s | %-10s | %-22s\n", "Шаг", "X (%)", "Q(X)", "Статус процесса");
    printf("-----------------------------------------------------------------\n");

    while (read_next_measurement(fp, &x, &line_num)) {
        q = calculate_q(x);
        state = check_control(x, q, lcl, ucl);

        if (*valid_count < subset_limit) {
            *subset_sum += q;
            (*actual_subset)++;
        }

        (*valid_count)++;
        print_state_row(*valid_count, x, q, state);
    }
}

/**
 * @brief Второй потоковый проход без массива для подсчета элементов Q[1..K] выше среднего
 */
void compute_statistics(FILE* fp, int actual_subset, double mean,
    int* count_above, double* percentage) {
    double x = 0.0;
    double q = 0.0;
    int step = 0;
    int line_num = 0;

    *count_above = 0;
    *percentage = 0.0;

    if (actual_subset <= 0) {
        return;
    }

    while (step < actual_subset && read_next_measurement(fp, &x, &line_num)) {
        q = calculate_q(x);
        if (q > mean) {
            (*count_above)++;
        }
        step++;
    }

    *percentage = ((double)(*count_above) / actual_subset) * 100.0;
}

/**
 * @brief Выводит результаты статистического анализа в stdout
 */
void print_statistics(int valid_count, int actual_subset, double mean,
    int count_above, double percentage) {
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
 * @brief Координирует работу с потоком (файл или stdin) и двухпроходную обработку
 */
void run_stream_processing(const char* filename, double lcl, double ucl,
    int subset_limit) {
    FILE* fp = NULL;
    FILE* tmp_fp = NULL;
    int valid_count = 0;
    int actual_subset = 0;
    int count_above = 0;
    double subset_sum = 0.0;
    double mean = 0.0;
    double percentage = 0.0;
    char buf[256];

    if (strcmp(filename, "-") == 0) {
        tmp_fp = tmpfile();
        if (!tmp_fp) {
            fprintf(stderr, "[ОШИБКА] Не удалось создать временный буфер для чтения stdin.\n");
            return;
        }
        fprintf(stderr, "[ИНФО] Введите показания X построчно (для завершения нажмите Ctrl+Z / Ctrl+D):\n");
        while (fgets(buf, sizeof(buf), stdin) != NULL) {
            fputs(buf, tmp_fp);
        }
        rewind(tmp_fp);
        fp = tmp_fp;
    }
    else {
        fp = fopen(filename, "r");
        if (!fp) {
            fprintf(stderr, "[ОШИБКА] Не удалось открыть входной файл '%s'.\n", filename);
            return;
        }
    }

    process_measurements(fp, lcl, ucl, subset_limit,
        &valid_count, &subset_sum, &actual_subset);

    if (valid_count == 0) {
        fprintf(stderr, "[ОШИБКА] Источник данных пуст или не содержит корректных измерений.\n");
        fclose(fp);
        return;
    }

    mean = subset_sum / actual_subset;

    /* Перематываем поток в начало для второго прохода статистики без массива */
    rewind(fp);
    compute_statistics(fp, actual_subset, mean, &count_above, &percentage);

    print_statistics(valid_count, actual_subset, mean, count_above, percentage);

    fclose(fp);
}
