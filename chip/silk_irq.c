/* NVIC and SysTick. The watchdog armed by the loader is never fed: the watch always reboots into the stock system. */
#include <nuttx/config.h>
#include <assert.h>
#include <nuttx/irq.h>
#include <nuttx/arch.h>
#include <nuttx/sched.h>
#include "nvic.h"
#include "arm_internal.h"
#include "chip.h"

#define PRIO32 (NVIC_SYSH_PRIORITY_DEFAULT * 0x01010101u)

static int silk_fault(int irq, void *context, void *arg)
{
  up_irq_save();
  PANIC();
  return 0;
}

static int silk_tick(int irq, void *context, void *arg)
{
  nxsched_process_timer();
  silk_lcd_tick();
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
  irq_attach(SILK_IRQ_HARDFAULT, arm_hardfault, NULL);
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
