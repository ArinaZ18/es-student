#include "stdio_text_protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdlib.h"

// Буфер для хранения вводимой строки
static char line_buffer[STDIO_TEXT_PROTOCOL_LINE_SIZE];

// Позиция следующего свободного элемента буфера
static uint32_t line_position = 0;

// Структура с разобранной командой
static command_t current_command;

// Флаг переполнения буфера
static bool line_truncated = false;

// Флаг для обработки пары символов CRLF
static bool skip_lf = false;


// Инициализация текстового протокола
void stdio_text_protocol_init(void)
{
    line_position = 0;
    line_buffer[0] = '\0';

    current_command = (command_t){0};

    line_truncated = false;
    skip_lf = false;
}


// Разделение готовой строки на имя команды и аргументы
static void parse_command(void)
{
    // Очищаем структуру перед заполнением
    current_command = (command_t){0};

    // Указатель на начало строки
    char *ptr = line_buffer;

    // Пропускаем начальные пробелы
    while (*ptr == ' ')
    {
        ptr++;
    }

    // Если строка пустая или состоит только из пробелов
    if (*ptr == '\0')
    {
        return;
    }

    // Первое слово — имя команды
    current_command.name = ptr;

    // Ищем конец имени команды
    while (*ptr != '\0' && *ptr != ' ')
    {
        ptr++;
    }

    // Если аргументов нет, разбор завершён
    if (*ptr == '\0')
    {
        return;
    }

    // Заменяем пробел на конец строки и переходим дальше
    *ptr++ = '\0';

    // Обрабатываем остальные слова как аргументы
    while (*ptr != '\0')
    {
        // Пропускаем пробелы между словами
        while (*ptr == ' ')
        {
            ptr++;
        }

        // Достигли конца строки
        if (*ptr == '\0')
        {
            break;
        }

        // Проверяем, не превышено ли число аргументов
        if (current_command.argc >= STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            current_command.truncated = true;
            return;
        }

        // Сохраняем указатель на начало аргумента
        current_command.argv[current_command.argc++] = ptr;

        // Ищем конец текущего аргумента
        while (*ptr != '\0' && *ptr != ' ')
        {
            ptr++;
        }

        // Разделяем аргумент и следующий за ним текст
        if (*ptr != '\0')
        {
            *ptr++ = '\0';
        }
    }
}


// Обработка одного символа из терминала
const command_t *stdio_text_protocol_handle(void)
{
    // Читаем символ без ожидания
    int ch = getchar_timeout_us(0);

    // Если символ не поступил, возвращаем NULL
    if (ch == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    // Если ранее получили CR, пропускаем следующий LF
    if (skip_lf)
    {
        skip_lf = false;

        if (ch == '\n')
        {
            return NULL;
        }
    }

    // Обработка конца строки
    if (ch == '\r' || ch == '\n')
    {
        // Если получили CR, запоминаем возможный следующий LF
        skip_lf = (ch == '\r');

        // Переводим курсор на новую строку в терминале
        putchar('\r');
        putchar('\n');

        // Завершаем строку нулевым символом
        line_buffer[line_position] = '\0';

        // Разбираем строку на команду и аргументы
        parse_command();

        // Переносим признак переполнения в структуру команды
        current_command.truncated |= line_truncated;
        line_position = 0;
        line_truncated = false;

        if (current_command.name == NULL) return NULL;
        return &current_command;
    }

    // Обработка Backspace
    if (ch == 0x08 || ch == 0x7f)
    {
        // Удаляем последний символ, если строка не пуста
        if (line_position > 0)
        {
            line_position--;

            // Завершаем строку на новой позиции
            line_buffer[line_position] = '\0';

            // Стираем символ на экране терминала
            printf("\b \b");
        }

        return NULL;
    }

    // Игнорируем непечатные символы
    if (ch < 32 || ch > 126)
    {
        return NULL;
    }

    // Проверяем, осталось ли место в буфере
    if (line_position < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
    {
        // Записываем символ и перемещаем позицию
        line_buffer[line_position++] = (char)ch;

        // Добавляем завершающий нулевой символ
        line_buffer[line_position] = '\0';

        // Повторяем введённый символ в терминале
        putchar(ch);
    }
    else
    {
        // Буфер переполнен: команду выполнять нельзя
        line_truncated = true;
    }

    return NULL;
}