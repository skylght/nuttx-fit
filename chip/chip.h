#ifndef __SILK_CHIP_H
#define __SILK_CHIP_H
#include <nuttx/config.h>
#include <arch/irq.h>
#define ARMV8M_PERIPHERAL_INTERRUPTS (NR_IRQS - SILK_IRQ_FIRST)
#ifndef __ASSEMBLY__
void silk_lcd_putc(int ch);
int silk_lcd_thread(int argc, char *argv[]);
void silk_lcd_flush_now(void);
void silk_note(const char *s);
#endif
#endif
