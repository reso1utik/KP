#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "funck.h"

int main(void) {
    setlocale(LC_ALL, "rus");

    // Параметры Варианта 6
    const double q0 = 49.59;
    const double lcl = q0 * 0.95; // 47.1105
    const double ucl = q0 * 1.05; // 52.0695
    const char* default_file = "input.txt";

    int mode = 0;
    int verbose = 1;

    printf("=== ЦИФРОВОЙ ДВОЙНИК: МОНИТОРИНГ РЕАКТОРА (ВАРИАНТ 6) ===\n");
    printf("Контрольные параметры: Q0 = %.2f | Допуск (+-5%%): %.4f .. %.4f\n\n", q0, lcl, ucl);

    printf("Выберите режим работы:\n");
    printf("1 - Сгенерировать тестовый файл '%s' (N = 60) и запустить обработку\n", default_file);
    printf("2 - Обработать существующий файл '%s'\n", default_file);
    printf("3 - Проверка контрольного примера (X = 55.00 %%)\n");
    printf("Ваш выбор: ");

    if (scanf("%d", &mode) != 1) {
        printf("Ошибка ввода режима.\n");
        return 1;
    }

    if (mode == 3) {
        double test_x = 55.00;
        double test_q = calculate_q(test_x);
        printf("\n[КОНТРОЛЬНЫЙ ПРИМЕР]\n");
        printf("Вход X = %.2f %% -> Вычислено Q = %.2f (Ожидается по ТЗ: 49.59)\n", test_x, test_q);
        return 0;
    }

    printf("Выводить все строки потока в консоль? (1 - Да, 0 - Сокращенно): ");
    if (scanf("%d", &verbose) != 1) {
        verbose = 1;
    }

    if (mode == 1) {
        if (!generate_test_file(default_file, 60)) {
            printf("Не удалось создать тестовый файл '%s'.\n", default_file);
            return 1;
        }
        printf("Файл '%s' успешно создан.\n", default_file);
    }

    process_stream(default_file, q0, lcl, ucl, verbose);

    return 0;
}
