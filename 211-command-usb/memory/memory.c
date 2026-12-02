#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "hardware/regs/addressmap.h" 
#include "pico/stdlib.h"
#include "memory.h"
#include "command.h"
#include "device.h"


extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

uint32_t data_variable = 100;
uint32_t bss_variable;

int main(void);

static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void fw_info(void)
{
    // считаем вызов: data_variable и bss_variable на единицу 
    data_variable++;
    bss_variable++;

    // адреса функций со сброшенным признаком Thumb
    int main(void);

    uintptr_t main_address = (uintptr_t)main;
    uintptr_t fw_info_address = (uintptr_t)fw_info;

    uint16_t *main_code = (uint16_t *)(main_address & ~1u);
    uint16_t *fw_info_code = (uint16_t *)(fw_info_address & ~1u);

    // локальная переменная и блок из кучи
    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(uint32_t));

    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
    }

    // шапка: объект, адрес, значение


    // main, fw_info  — адрес с признаком Thumb и два байта по сброшенному адресуs

    printf("main:    %p  0x%04x\n", (void *)main_code, *main_code);
    printf("fw_info: %p  0x%04x\n", (void *)fw_info_code, *fw_info_code);

    // commands       — адрес массива

    printf("commands: %p\n", (void *)commands);

    // обработчики    — имя команды и адрес обработчика, строкой на команду
    for (uint i = 0; i < command_count; i++){
        printf("%s: %p\n", commands[i].name, (void *)commands[i].handler);
    }

    // константы      — адрес и значение строк паспорта из device.h
    printf("DEVICE_PROJECT:%p  %s\n", (void *)DEVICE_PROJECT, DEVICE_PROJECT);

    printf("DEVICE_BOARD: %p  %s\n", (void *)DEVICE_BOARD, DEVICE_BOARD);
    // data_variable  — адрес и значение, секция .data
    printf("data_variable:  %p  %u\n", (void *)&data_variable, (unsigned)data_variable);
    // bss_variable   — адрес и значение, секция .bss
    printf("bss_variable:   %p  %u\n", (void *)&bss_variable, (unsigned)bss_variable);
    // stack_variable — адрес и значение
    printf("stack_variable: %p  %u\n", (void *)&stack_variable, (unsigned)stack_variable);
    // heap_variable  — адрес и значение
    if (heap_variable != NULL)
    {
    printf("heap_variable:  %p  %u\n", (void *)heap_variable, (unsigned)*heap_variable);
    }

    // возвращаем блок кучи
    free(heap_variable);
}


void mem_info(void)
{
    // шапка таблицы: область, начало, конец, размер

    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);

    // flash — XIP_BASE и PICO_FLASH_SIZE_BYTES

    row("sram", SRAM_BASE, SRAM_BASE + 264 * 1024);
    // sram — базовый адрес из SDK, размер из datasheet


    row("rom", ROM_BASE, ROM_BASE + 16 * 1024);
    // rom — базовый адрес из SDK, размер из datasheet


    // image — от __flash_binary_start до __flash_binary_end
    row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    // free  — от __flash_binary_end до конца флеш-памяти
    row("free", (uintptr_t)&__flash_binary_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    // boot2 — от __boot2_start__ до __boot2_end__
    row("boot2",(uintptr_t)&__boot2_start__,(uintptr_t)&__boot2_end__);
    // text  — от __boot2_end__ до __etext: код и константы
    row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);

    // data flash — хранение .data, от __etext, длиной с .data

    // data ram   — работа .data, от __data_start__ до __data_end__

    row("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + ((uintptr_t)&__data_end__ - (uintptr_t)&__data_start__));

    row("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    // bss        — от __bss_start__ до __bss_end__

    row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    // heap       — от __bss_end__ до __HeapLimit

    row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    // stack      — от __StackBottom до __StackTop
    row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    // итог: образ во флеш и из чего он сложился
    // итог: свободно во флеш-памяти из всего её объёма
    // итог: занято в ОЗУ — .data и .bss
    // итог: свободно в ОЗУ — под кучу и под стек


    uintptr_t boot2_size =
        (uintptr_t)&__boot2_end__ - (uintptr_t)&__boot2_start__;

    uintptr_t text_size =
        (uintptr_t)&__etext - (uintptr_t)&__boot2_end__;

    uintptr_t data_size =
        (uintptr_t)&__data_end__ - (uintptr_t)&__data_start__;

    uintptr_t bss_size =
        (uintptr_t)&__bss_end__ - (uintptr_t)&__bss_start__;

    uintptr_t flash_image = boot2_size + text_size + data_size;

    uintptr_t flash_free =
        XIP_BASE + PICO_FLASH_SIZE_BYTES -
        (uintptr_t)&__flash_binary_end;

    uintptr_t ram_used = data_size + bss_size;

    uintptr_t heap_size =
        (uintptr_t)&__HeapLimit - (uintptr_t)&__bss_end__;

    uintptr_t stack_size =
        (uintptr_t)&__StackTop - (uintptr_t)&__StackBottom;

    uintptr_t ram_free = heap_size + stack_size;

    printf("total\n");
    printf("  flash image %8u = boot2 %u + text %u + data %u\n",
           (unsigned)flash_image,
           (unsigned)boot2_size,
           (unsigned)text_size,
           (unsigned)data_size);

    printf("  flash free  %8u of %u\n",
           (unsigned)flash_free,
           (unsigned)PICO_FLASH_SIZE_BYTES);

    printf("  ram used    %8u = data %u + bss %u\n",
           (unsigned)ram_used,
           (unsigned)data_size,
           (unsigned)bss_size);

    printf("  ram free    %8u for heap and %u for stack\n",
           (unsigned)heap_size,
           (unsigned)stack_size);
}

