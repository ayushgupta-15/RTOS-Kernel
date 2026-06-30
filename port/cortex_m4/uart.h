#ifndef UART_H
#define UART_H

#include <stdint.h>

#define UART0_BASE 0x4000C000
#define UART0_DR   (*((volatile uint32_t *)(UART0_BASE + 0x000)))
#define UART0_FR   (*((volatile uint32_t *)(UART0_BASE + 0x018)))

static inline void uart_putc(char c) {
    // Wait until transmit FIFO is not full
    while (UART0_FR & (1 << 5));
    UART0_DR = c;
}

static inline void uart_puts(const char *s) {
    while (*s) {
        uart_putc(*s++);
    }
}

#endif
