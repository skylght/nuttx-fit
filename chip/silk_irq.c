/* NVIC and SysTick. The watchdog armed by the loader is never fed: the watch always reboots into the stock system. */
#include <nuttx/config.h>
#include <stdio.h>
#include <nuttx/irq.h>
#include <nuttx/arch.h>
#include <nuttx/sched.h>
#include "nvic.h"
#include "arm_internal.h"
#include "chip.h"

#define PRIO32 (NVIC_SYSH_PRIORITY_DEFAULT * 0x01010101u)

static uint32_t g_crash[4];

static void silk_crash(void)
{
  char line[24];

  __asm__ volatile("cpsid i");
  snprintf(line, sizeof(line), "ERRO %lu", (unsigned long)g_crash[0]);
  silk_note(line);
  snprintf(line, sizeof(line), "pc %08lx", (unsigned long)g_crash[1]);
  silk_note(line);
  snprintf(line, sizeof(line), "lr %08lx", (unsigned long)g_crash[2]);
  silk_note(line);
  snprintf(line, sizeof(line), "cfsr %08lx", (unsigned long)g_crash[3]);
  silk_note(line);
  for (; ; );
}

/* Return from the fault into silk_crash(), so that the panel is driven from
 * the interrupted mode instead of from inside the fault handler.
 */

static int silk_fault(int irq, void *context, void *arg)
{
  uint32_t *regs = (uint32_t *)context;

  g_crash[0] = irq;
  g_crash[1] = regs[REG_PC];
  g_crash[2] = regs[REG_LR];
  g_crash[3] = getreg32(NVIC_CFAULTS);
  putreg32(g_crash[3], NVIC_CFAULTS);
  regs[REG_PC]   = (uint32_t)silk_crash & ~1;
  regs[REG_XPSR] = 0x01000000;
  return 0;
}

/* An SVC issued with interrupts masked arrives as a hard fault: leave that
 * one to the common code.
 */

static int silk_hardfault(int irq, void *context, void *arg)
{
  uint32_t *regs = (uint32_t *)context;
  uint16_t *pc = (uint16_t *)regs[REG_PC];

  if ((pc[-1] & 0xff00) == 0xdf00)
    {
      return arm_hardfault(irq, context, arg);
    }

  return silk_fault(irq, context, arg);
}

static int silk_tick(int irq, void *context, void *arg)
{
  nxsched_process_timer();
  return 0;
}

void up_irqinitialize(void)
{
  int i;

  for (i = 0; i < NR_IRQS - SILK_IRQ_FIRST; i += 32)
    {
      putreg32(0xffffffff, NVIC_IRQ_CLEAR(i));
    }

  putreg32((uint32_t)_vectors, NVIC_VECTAB);
  putreg32(PRIO32, NVIC_SYSH4_7_PRIORITY);
  putreg32(PRIO32, NVIC_SYSH8_11_PRIORITY);
  putreg32(PRIO32, NVIC_SYSH12_15_PRIORITY);

  irq_attach(SILK_IRQ_SVCALL, arm_svcall, NULL);
  irq_attach(SILK_IRQ_HARDFAULT, silk_hardfault, NULL);
  irq_attach(SILK_IRQ_NMI, silk_fault, NULL);
  irq_attach(SILK_IRQ_MEMFAULT, silk_fault, NULL);
  irq_attach(SILK_IRQ_BUSFAULT, silk_fault, NULL);
  irq_attach(SILK_IRQ_USAGEFAULT, silk_fault, NULL);

  /* SVCall above the BASEPRI mask, as the common armv8-m code expects */

  modifyreg32(NVIC_SYSH8_11_PRIORITY, 0xff000000u, (uint32_t)NVIC_SYSH_SVCALL_PRIORITY << 24);

  up_irq_enable();
  silk_note("2 irq");
}

void up_timer_initialize(void)
{
  irq_attach(SILK_IRQ_SYSTICK, silk_tick, NULL);
  putreg32(CONFIG_SILK_CPU_CLOCK / (1000000 / CONFIG_USEC_PER_TICK) - 1, NVIC_SYSTICK_RELOAD);
  putreg32(0, NVIC_SYSTICK_CURRENT);
  silk_note("3 timer");
  putreg32(7, NVIC_SYSTICK_CTRL);
}

void up_enable_irq(int irq)
{
  if (irq >= SILK_IRQ_FIRST)
    {
      int n = irq - SILK_IRQ_FIRST;
      putreg32(1u << (n & 31), NVIC_IRQ_ENABLE(n));
    }
}

void up_disable_irq(int irq)
{
  if (irq >= SILK_IRQ_FIRST)
    {
      int n = irq - SILK_IRQ_FIRST;
      putreg32(1u << (n & 31), NVIC_IRQ_CLEAR(n));
    }
}

void arm_ack_irq(int irq)
{
}
