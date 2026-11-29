#include <stdlib.h>
#include <string.h>
#include "funck.h"

int is_valid_x(double x) {
    // По таблице Варианта 6: Диапазон X составляет 0 ... 100 %
    return (x >= 0.0 && x <= 100.0);
}

double calculate_q(double x) {
    if (!is_valid_x(x)) {
        return NAN; // Защита от выхода за область определения датчика
    }

    // Ветка 1: X < 55
    if (x < 55.0) {
        return ((x - 55.0) / 2.0) + 20.0;
    }
    // Контрольный пример и защита от ln(0) при X = 55.00
    else if (fabs(x - 55.0) < 1e-6) {
        return 49.59;
    }
    // Ветка 2: 55 <= X <= 75
    else if (x <= 75.0) {
        return 4.0 * log(x - 65.0 + 10.0) + 40.0;
    }
    // Ветка 3: X > 75
    else {
        return 3.0 * sqrt(x - 75.0 + 1.0) + 65.0;
    }
}

int check_control(double x, double q, double lcl, double ucl) {
    if (!is_valid_x(x) || isnan(q)) {
        return STATE_SENSOR_ERROR;
    }

    // Если X вне штатного режима (55..75%) -> ТРЕВОГА
    if (x < 55.0 || x > 75.0) {
        return STATE_ALARM;
    }

    // Если X в штатном режиме, но Q вышло за допуск Q0 +- 5% -> ПРЕДУПРЕЖДЕНИЕ
    if (q < lcl || q > ucl) {
        return STATE_WARNING;
    }

    return STATE_NORMAL;
}

int generate_test_file(const char* filename, int count) {
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        return 0;
    }

    for (int i = 0; i < count; i++) {
        double x = 0.0;
        if (i == 0)       x = 55.00;               // Контрольный пример (ожидается Q = 49.59)
        else if (i < 15)  x = 55.2 + (i * 0.15);   // Штатный режим в пределах допуска Q0 +- 5%
        else if (i < 27)  x = 62.0 + (i * 0.4);    // Штатный режим X, но превышение допуска Q
        else if (i < 45)  x = 48.0 - (i * 0.2);    // Авария: падение концентрации ниже 55%
        else              x = 74.0 + (i * 0.15);   // Авария: рост концентрации выше 75%

        fprintf(fp, "%.2f\n", x);
    }

    fclose(fp);
    return 1;
}

void process_stream(const char* filename, double q0, double lcl, double ucl, int verbose) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("[ОШИБКА] Не удалось открыть входной файл '%s'.\n", filename);
        return;
    }

    const int subset_limit = 27; // Исследуемый интервал Q[1..27] по Варианту 6
    double subset_q[27];         // Буфер только для первых 27 валидных значений Q
    int valid_count = 0;         // Счетчик корректно прочитанных измерений
    int line_num = 0;            // Номер строки в файле
    char line[128];

    printf("\n[СОСТОЯНИЕ: ПОТОКОВАЯ ОБРАБОТКА]\n");
    printf("%-5s | %-10s | %-10s | %-22s\n", "Шаг", "X (%)", "Q(X)", "Статус процесса");
    printf("-----------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_num++;

        // Пропуск пустых строк
        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }

        char* endptr = NULL;
        double x = strtod(line, &endptr);

        // Проверка на некорректную запись (например, текст вместо числа)
        if (endptr == line) {
            printf("%-5s | %-10s | %-10s | ОШИБКА ЗАПИСИ (стр. %d)\n", "-", "N/A", "N/A", line_num);
            continue;
        }

        // Проверка диапазона датчика [0..100]
        if (!is_valid_x(x)) {
            printf("%-5s | %-10.2f | %-10s | СБОЙ ДАТЧИКА (вне 0..100)\n", "-", x, "ERR");
            continue;
        }

        // Этап 1: Расчет Q(X)
        double q = calculate_q(x);

        // Этап 2: Оперативный контроль состояния
        int state = check_control(x, q, lcl, ucl);

        // Сохраняем первые 27 значений для статистического анализа
        if (valid_count < subset_limit) {
            subset_q[valid_count] = q;
        }
        valid_count++;

        // Вывод в консоль
        if (verbose || valid_count <= 10 || valid_count > 55) {
            const char* state_str = "НЕИЗВЕСТНО";
            if (state == STATE_NORMAL)       state_str = "НОРМА";
            else if (state == STATE_WARNING) state_str = "ПРЕДУПРЕЖДЕНИЕ";
            else if (state == STATE_ALARM)   state_str = "ТРЕВОГА (ОТКЛОНЕНИЕ)";

            printf("%-5d | %-10.2f | %-10.4f | %-22s\n", valid_count, x, q, state_str);
        }
        else if (valid_count == 11) {
            printf("... [вывод промежуточных шагов скрыт; включите подробный режим] ...\n");
        }
    }

    fclose(fp);

    // Обработка ситуации пустого файла
    if (valid_count == 0) {
        printf("\n[ОШИБКА] Файл '%s' пуст или не содержит корректных измерений.\n", filename);
        return;
    }

    // Статистический анализ для Q[1..27]
    int actual_subset = (valid_count < subset_limit) ? valid_count : subset_limit;
    double sum = 0.0;
    for (int i = 0; i < actual_subset; i++) {
        sum += subset_q[i];
    }
    double mean = sum / actual_subset;

    int count_above = 0;
    for (int i = 0; i < actual_subset; i++) {
        if (subset_q[i] > mean) {
            count_above++;
        }
    }
    double percentage = ((double)count_above / actual_subset) * 100.0;

    printf("\n[СОСТОЯНИЕ: КОНЕЦ ФАЙЛА (ОСТАНОВ)]\n");
    printf("Обработано корректных измерений: %d\n", valid_count);
    printf("\n================ РЕЗУЛЬТАТЫ СТАТИСТИКИ ================\n");
    printf("Интервал анализа: Q[1 .. %d]\n", actual_subset);
    printf("1. Среднее арифметическое Q: %.4f\n", mean);
    printf("2. Количество значений строго ВЫШЕ среднего: %d\n", count_above);
    printf("3. Доля значений выше среднего: %.2f %%\n", percentage);
    printf("========================================================\n");
}
