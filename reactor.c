#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "reactor.h"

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

    if (fabs(x - 55.0) < 1e-6) {
        return 49.59;
    }
    else if (x < 55.0) {
        return ((x - 55.0) / 2.0) + 20.0;
    }
    else if (x <= 75.0) {
        return 4.0 * log(x - 65.0 + 10.0) + 40.0;
    }
    else {
        return 3.0 * sqrt(x - 75.0 + 1.0) + 65.0;
    }
}

/**
 * @brief Считывает и валидирует очередную запись X из входного потока через fscanf
 *        Поддерживает завершение ввода по ключевому слову "exit" или EOF
 */
int read_next_measurement(FILE* fp, double* x, int reset_counter) {
    static int record_num = 0;
    double val = 0.0;
    int scan_res = 0;
    char token[32];
    int ch = 0;

    if (reset_counter) {
        record_num = 0;
    }

    while (1) {
        scan_res = fscanf(fp, "%lf", &val);

        if (scan_res == EOF) {
            return 0;
        }

        if (scan_res != 1) {
            /* Считываем ошибочное слово (токен), чтобы проверить, не команда ли это выхода */
            if (fscanf(fp, "%31s", token) == EOF) {
                return 0;
            }

            if (strcmp(token, "exit") == 0 || strcmp(token, "EXIT") == 0) {
                /* Очищаем остаток строки до '\n' перед выходом, чтобы не мешать меню */
                while ((ch = fgetc(fp)) != '\n' && ch != EOF) {
                }
                return 0;
            }

            record_num++;
            fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректная запись (позиция %d): пропуск.\n", record_num);

            /* Пропускаем остаток ошибочной строки до символа новой строки */
            while ((ch = fgetc(fp)) != '\n' && ch != EOF) {
            }
            if (ch == EOF) {
                return 0;
            }
            continue;
        }

        record_num++;

        if (!is_valid_x(val)) {
            fprintf(stderr, "[СБОЙ ДАТЧИКА] Значение X = %.2f (позиция %d) вне диапазона [0..100]: пропуск.\n",
                val, record_num);
            continue;
        }

        *x = val;
        return 1;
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
 * @brief Генерирует текстовый файл с имитацией показаний датчика X (разделитель — точка)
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
 * @brief Форматирует и печатает строку измерения и статуса в стандартный вывод stdout
 */
void print_measurement_row(int step, double x, double q, ProcessState state) {
    const char* state_str = "НЕИЗВЕСТНО";

    switch (state) {
    case STATE_NORMAL:
        state_str = "НОРМА";
        break;
    case STATE_WARNING:
        state_str = "ПРЕДУПРЕЖДЕНИЕ";
        break;
    case STATE_ALARM:
        state_str = "ТРЕВОГА (ОТКЛОНЕНИЕ)";
        break;
    case STATE_SENSOR_ERROR:
        state_str = "СБОЙ ДАТЧИКА";
        break;
    }

    printf("%-5d | %-10.2f | %-10.4f | %-22s\n", step, x, q, state_str);
}

/**
 * @brief Первый потоковый проход: вычисление Q, онлайн-контроль, вывод и накопление суммы Q[1..K]
 */
StreamResult process_measurements(FILE* fp, double lcl, double ucl, int subset_limit) {
    StreamResult res = { 0, 0.0, 0 };
    double x = 0.0;
    double q = 0.0;
    int is_first = 1;
    ProcessState state = STATE_NORMAL;

    printf("\n[СОСТОЯНИЕ: ПОТОКОВАЯ ОБРАБОТКА]\n");
    printf("%-5s | %-10s | %-10s | %-22s\n", "Шаг", "X (%)", "Q(X)", "Статус процесса");
    printf("-----------------------------------------------------------------\n");

    while (read_next_measurement(fp, &x, is_first)) {
        is_first = 0;
        q = calculate_q(x);
        state = check_control(x, q, lcl, ucl);

        if (res.valid_count < subset_limit) {
            res.subset_sum += q;
            res.actual_subset++;
        }

        res.valid_count++;
        print_measurement_row(res.valid_count, x, q, state);
    }

    return res;
}

/**
 * @brief Второй потоковый проход без массива для подсчета элементов Q[1..K] выше среднего
 */
int compute_statistics(FILE* fp, int actual_subset, double mean) {
    double x = 0.0;
    double q = 0.0;
    int step = 0;
    int count_above = 0;
    int is_first = 1;

    if (actual_subset <= 0) {
        return 0;
    }

    while (step < actual_subset && read_next_measurement(fp, &x, is_first)) {
        is_first = 0;
        q = calculate_q(x);
        if (q > mean) {
            count_above++;
        }
        step++;
    }

    return count_above;
}

/**
 * @brief Выводит результаты статистического анализа в stdout
 */
void print_statistics(int valid_count, int actual_subset, double mean, int count_above) {
    double percentage = 0.0;

    printf("\n[СОСТОЯНИЕ: КОНЕЦ ПОТОКА (ОСТАНОВ)]\n");
    printf("Обработано корректных измерений: %d\n", valid_count);
    printf("\n================ РЕЗУЛЬТАТЫ СТАТИСТИКИ ================\n");
    printf("Интервал анализа: Q[1 .. %d]\n", actual_subset);
    printf("1. Среднее арифметическое Q: %.4f\n", mean);

    if (count_above >= 0 && actual_subset > 0) {
        percentage = ((double)count_above / actual_subset) * 100.0;
        printf("2. Количество значений строго ВЫШЕ среднего: %d\n", count_above);
        printf("3. Доля значений выше среднего: %.2f %%\n", percentage);
    }
    else {
        printf("2. Подсчет значений выше среднего недоступен для прямого потока stdin (невозможен повторный проход без буферизации).\n");
    }

    printf("========================================================\n");
}

/**
 * @brief Координирует работу с потоком (файл или stdin) без промежуточных буферов
 */
void run_stream_processing(const char* filename, double lcl, double ucl, int subset_limit) {
    FILE* fp = NULL;
    StreamResult res;
    int is_stdin = (strcmp(filename, "-") == 0);
    int count_above = -1;
    double mean = 0.0;

    if (is_stdin) {
        fp = stdin;
        fprintf(stderr, "[ИНФО] Прямое чтение из stdin. Введите показания X (введите 'exit' для завершения):\n");
    }
    else {
        fp = fopen(filename, "r");
        if (!fp) {
            fprintf(stderr, "[ОШИБКА] Не удалось открыть входной файл '%s'.\n", filename);
            return;
        }
    }

    res = process_measurements(fp, lcl, ucl, subset_limit);

    if (res.valid_count == 0) {
        fprintf(stderr, "[ОШИБКА] Источник данных пуст или не содержит корректных измерений.\n");
        if (!is_stdin) {
            fclose(fp);
        }
        else {
            clearerr(stdin);
        }
        return;
    }

    mean = res.subset_sum / res.actual_subset;

    /* Второй проход без массива возможен только для файла (rewind для stdin не определен стандартом C) */
    if (!is_stdin) {
        rewind(fp);
        count_above = compute_statistics(fp, res.actual_subset, mean);
        fclose(fp);
    }
    else {
        clearerr(stdin);
    }

    print_statistics(res.valid_count, res.actual_subset, mean, count_above);
}
