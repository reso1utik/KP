#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "reactor.h"

/**
 * @brief Безопасно очищает остаток строки во входном буфере до '\n' или EOF
 */
static void clear_input_buffer(void) {
    int ch = 0;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Пропуск оставшихся символов в строке */
    }
}

/**
 * @brief Точка входа: интерактивное меню управления цифровым двойником реактора
 */
int main(void) {
    double q0 = 49.59;
    double tol_percent = 5.0;
    double lcl = q0 * (1.0 - tol_percent / 100.0);
    double ucl = q0 * (1.0 + tol_percent / 100.0);
    int total_n = 60;
    int subset_k = 27;
    int mode = 0;
    char default_file[256] = "input.txt";
    char input_buf[256];
    double test_x = 55.00;
    double test_q = 0.0;
    size_t len = 0;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");


    while (1) {
        lcl = q0 * (1.0 - tol_percent / 100.0);
        ucl = q0 * (1.0 + tol_percent / 100.0);

        printf("\n=== ЦИФРОВОЙ ДВОЙНИК: МОНИТОРИНГ РЕАКТОРА (ВАРИАНТ 6) ===\n");
        printf("Текущие настройки:\n");
        printf("  Файл по умолчанию: '%s' | N = %d | Интервал статистики: Q[1..%d]\n",
            default_file, total_n, subset_k);
        printf("  Q0 = %.2f | Допуск (+-%.1f%%): %.4f .. %.4f\n\n",
            q0, tol_percent, lcl, ucl);

        printf("Выберите действие:\n");
        printf("  1 - Сгенерировать тестовый файл '%s' (N = %d) и запустить обработку\n", default_file, total_n);
        printf("  2 - Обработать существующий файл (указать имя или '%s')\n", default_file);
        printf("  3 - Считать поток данных со стандартного ввода (stdin)\n");
        printf("  4 - Проверка контрольного примера (X = 55.00 %%)\n");
        printf("  5 - Настроить параметры (Q0, допуск, N, K)\n");
        printf("  0 - Выход\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &mode) != 1) {
            fprintf(stderr, "[ОШИБКА] Некорректный ввод пункта меню или достигнут EOF.\n");
            return 1;
        }
        clear_input_buffer();

        if (mode == 0) {
            printf("Завершение работы программы.\n");
            break;
        }
        else if (mode == 1) {
            if (generate_test_file(default_file, total_n)) {
                printf("Файл '%s' успешно создан.\n", default_file);
                run_stream_processing(default_file, lcl, ucl, subset_k);
            }
        }
        else if (mode == 2) {
            printf("Введите имя файла (или нажмите Enter для '%s'): ", default_file);
            if (fgets(input_buf, sizeof(input_buf), stdin) != NULL) {
                len = strlen(input_buf);
                while (len > 0 && (input_buf[len - 1] == '\n' || input_buf[len - 1] == '\r')) {
                    input_buf[--len] = '\0';
                }
            }
            else {
                input_buf[0] = '\0';
            }

            if (input_buf[0] == '\0') {
                run_stream_processing(default_file, lcl, ucl, subset_k);
            }
            else {
                run_stream_processing(input_buf, lcl, ucl, subset_k);
            }
        }
        else if (mode == 3) {
            run_stream_processing("-", lcl, ucl, subset_k);
        }
        else if (mode == 4) {
            test_q = calculate_q(test_x);
            printf("\n[КОНТРОЛЬНЫЙ ПРИМЕР]\n");
            printf("Вход X = %.2f %% -> Вычислено Q = %.2f (Ожидается по ТЗ: 49.59)\n", test_x, test_q);
        }
        else if (mode == 5) {
            printf("Введите базовое значение Q0 (по умолчанию 49.59): ");
            if (scanf("%lf", &q0) != 1 || q0 <= 0.0) {
                fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректное Q0, оставлено 49.59.\n");
                q0 = 49.59;
            }
            printf("Введите допуск в процентах (по умолчанию 5.0): ");
            if (scanf("%lf", &tol_percent) != 1 || tol_percent <= 0.0) {
                fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректный допуск, оставлено 5.0%%.\n");
                tol_percent = 5.0;
            }
            printf("Введите количество измерений для генерации N (по умолчанию 60): ");
            if (scanf("%d", &total_n) != 1 || total_n <= 0) {
                fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректное N, оставлено 60.\n");
                total_n = 60;
            }
            printf("Введите размер выборки статистики K (по умолчанию 27): ");
            if (scanf("%d", &subset_k) != 1 || subset_k <= 0) {
                fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Некорректное K, оставлено 27.\n");
                subset_k = 27;
            }
            clear_input_buffer();
        }
        else {
            fprintf(stderr, "[ПРЕДУПРЕЖДЕНИЕ] Неизвестный пункт меню.\n");
        }
    }

    return 0;
}
