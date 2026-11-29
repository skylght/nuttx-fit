#ifndef __ARCH_CHIP_IRQ_H
#define __ARCH_CHIP_IRQ_H
#include <nuttx/config.h>
#define SILK_IRQ_NMI         2
#define SILK_IRQ_HARDFAULT   3
#define SILK_IRQ_MEMFAULT    4
#define SILK_IRQ_BUSFAULT    5
#define SILK_IRQ_USAGEFAULT  6
#define SILK_IRQ_SVCALL      11
#define SILK_IRQ_PENDSV      14
#define SILK_IRQ_SYSTICK     15
#define SILK_IRQ_FIRST       16
#define NR_IRQS              (16 + 112)
#endif
