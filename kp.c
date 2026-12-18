#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "funck.h"

/**
 * @brief Очищает буфер стандартного ввода до символа новой строки или конца файла.
 */
static void clear_input_buffer(void) {
    int c = 0;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

/**
 * @brief Точка входа в программу: циклическое меню на основе switch с пунктом выхода.
 * @return 0 при штатном завершении работы; 1 при критической ошибке ввода.
 */
int main(void) {
    const double q0 = 49.59;
    const double lcl = q0 * 0.95;
    const double ucl = q0 * 1.05;
    const int subset_limit = 27;
    char filename[256] = "input.txt";
    int mode = -1;
    double test_x = 55.00;
    double test_q = 0.0;

    setlocale(LC_ALL, "rus");

    printf("=== ЦИФРОВОЙ ДВОЙНИК: МОНИТОРИНГ РЕАКТОРА (ВАРИАНТ 6) ===\n");
    printf("Контрольные параметры: Q0 = %.2f | Допуск (+-5%%): %.4f .. %.4f\n", q0, lcl, ucl);

    do {
        printf("\n-----------------------------------------------------------------\n");
        printf("Выберите режим работы:\n");
        printf("1 - Сгенерировать тестовый файл 'input.txt' (N = 60) и запустить обработку\n");
        printf("2 - Обработать существующий файл (указать имя)\n");
        printf("3 - Проверка контрольного примера (X = 55.00 %%)\n");
        printf("0 - Выход из программы\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &mode) != 1) {
            if (feof(stdin)) {
                break;
            }
            fprintf(stderr, "[ОШИБКА] Некорректный ввод. Введите цифру от 0 до 3.\n");
            clear_input_buffer();
            mode = -1;
            continue;
        }
        clear_input_buffer();

        switch (mode) {
        case 1:
            strcpy(filename, "input.txt");
            if (generate_test_file(filename, 60)) {
                printf("Файл '%s' успешно создан.\n", filename);
                process_stream(filename, q0, lcl, ucl, subset_limit);
            }
            break;

        case 2:
            printf("Введите имя входного файла (по умолчанию input.txt): ");
            if (fgets(filename, sizeof(filename), stdin) != NULL) {
                filename[strcspn(filename, "\r\n")] = '\0';
                if (filename[0] == '\0') {
                    strcpy(filename, "input.txt");
                }
            }
            process_stream(filename, q0, lcl, ucl, subset_limit);
            break;

        case 3:
            test_q = calculate_q(test_x);
            printf("\n[КОНТРОЛЬНЫЙ ПРИМЕР]\n");
            printf("Вход X = %.2f %% -> Вычислено Q = %.2f (Ожидается по ТЗ: 49.59)\n", test_x, test_q);
            break;

        case 0:
            printf("Завершение работы программы.\n");
            break;

        default:
            fprintf(stderr, "[ОШИБКА] Неизвестный пункт меню: %d. Выберите число от 0 до 3.\n", mode);
            break;
        }
    } while (mode != 0);

    return 0;
}
