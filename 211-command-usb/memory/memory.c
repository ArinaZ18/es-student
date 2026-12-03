#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "hardware/regs/addressmap.h" 
#include "pico/stdlib.h"
#include "memory.h"
#include "command.h"
#include "device.h" 
#include "led.h"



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
    uintptr_t main_address = (uintptr_t)main;
    uintptr_t fw_info_address = (uintptr_t)fw_info;

    uintptr_t main_code_address = main_address & ~1u;
    uintptr_t fw_info_code_address = fw_info_address & ~1u;

    uint16_t *main_code = (uint16_t *)main_code_address;
    uint16_t *fw_info_code = (uint16_t *)fw_info_code_address;

    uint32_t stack_variable = 1946;

    uint32_t *heap_variable = malloc(sizeof(uint32_t));

    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
    }

    data_variable++;
    bss_variable++;

    printf("object          address     value\n");

    printf("main            0x%08lx  0x%04x\n",
           (unsigned long)main_address,
           (unsigned)*main_code);

    printf("fw_info         0x%08lx  0x%04x\n",
           (unsigned long)fw_info_address,
           (unsigned)*fw_info_code);

    printf("commands        0x%08lx\n",
           (unsigned long)(uintptr_t)commands);

    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-14s 0x%08lx\n",
               commands[i].name,
               (unsigned long)(uintptr_t)commands[i].handler);
    }

    printf("DEVICE_PROJECT  0x%08lx  %s\n",
           (unsigned long)(uintptr_t)DEVICE_PROJECT,
           DEVICE_PROJECT);

    printf("DEVICE_BOARD    0x%08lx  %s\n",
           (unsigned long)(uintptr_t)DEVICE_BOARD,
           DEVICE_BOARD);

    printf("data_variable   0x%08lx  %u\n",
           (unsigned long)(uintptr_t)&data_variable,
           (unsigned)data_variable);

    printf("bss_variable    0x%08lx  %u\n",
           (unsigned long)(uintptr_t)&bss_variable,
           (unsigned)bss_variable);

    printf("stack_variable  0x%08lx  %u\n",
           (unsigned long)(uintptr_t)&stack_variable,
           (unsigned)stack_variable);

    if (heap_variable != NULL)
    {
        printf("heap_variable   0x%08lx  %u\n",
               (unsigned long)(uintptr_t)heap_variable,
               (unsigned)*heap_variable);
    }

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


void boot_info(void)
{
    const uint32_t *vectors = (const uint32_t *)0x10000100;

    uint32_t stack_top = vectors[0];
    uint32_t reset_handler = vectors[1];

    printf("vector table   0x%08lx\n",
           (unsigned long)0x10000100);

    printf("  stack top    0x%08lx\n",
           (unsigned long)stack_top);

    printf("  reset        0x%08lx\n",
           (unsigned long)reset_handler);

    printf("  reset (even) 0x%08lx\n",
           (unsigned long)(reset_handler & ~1u));

    volatile uint32_t *gpio_in =
        (volatile uint32_t *)0xd0000004;

    uint32_t level = (*gpio_in >> led_pin()) & 1u;

    printf("gpio in        0xd0000004\n");

    printf("  led bit      %u\n", (unsigned)level);

    printf("  gpio_get     %u\n",
           (unsigned)gpio_get(led_pin()));
}
   