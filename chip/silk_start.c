/* Entry, heap and nothing else: the loader already put the image in PSRAM and the vendor firmware already set up clocks. */
#include <nuttx/config.h>
#include <stdint.h>
#include <nuttx/init.h>
#include <nuttx/arch.h>
#include <nuttx/kmalloc.h>
#include <arch/board/board.h>
#include "arm_internal.h"
#include "chip.h"

const uintptr_t g_idle_topstack = (uintptr_t)_ebss + CONFIG_IDLETHREAD_STACKSIZE;

void __start(void)
{
  uint32_t *dest;
  for (dest = (uint32_t *)_sbss; dest < (uint32_t *)_ebss; )
    {
      *dest++ = 0;
    }

  silk_note("1 start");
  nx_start();
  for (; ; );
}

void up_allocate_heap(void **heap_start, size_t *heap_size)
{
  *heap_start = (void *)g_idle_topstack;
  *heap_size  = CONFIG_RAM_START + CONFIG_RAM_SIZE - g_idle_topstack;
}
