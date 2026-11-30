/* Text console on the panel. Uses the same register reads and firmware routines that were verified on a real watch (AZA3). */
#include <nuttx/config.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <nuttx/arch.h>
#include <nuttx/clock.h>
#include "chip.h"
#include "silk_font.h"

#define REG(a)        (*(volatile uint32_t *)(a))
#define LCD_FLUSH(a)  ((void (*)(uint32_t))0x2c09d2e1u)(a)
#define LCD_FIFO(on)  ((void (*)(uint32_t))0x2c09d0e1u)(on)
#define LCD_UNLOCK(i) ((void (*)(uint32_t))0x2c2bdbf9u)(i)

#define W     256
#define H     402
#define LEFT  8
#define TOP   24
#define COLS  ((W - 2 * LEFT) / FONT_W)
#define ROWS  ((H - 2 * TOP) / FONT_H)

static char g_text[ROWS][COLS];
static char g_status[COLS + 1];
static int g_row, g_col, g_esc, g_busy;
static volatile int g_dirty;
static uint32_t g_fb;

#ifdef CONFIG_SILK_QEMU
static void semi_putc(char c);
static void semi_puts(const char *s);
#endif

static uint32_t framebuffer(void)
{
  if (g_fb == 0)
    {
      g_fb = REG(0x402000f4);
      if (REG(0x402001bc) & 0x8000)
        {
          g_fb -= REG(0x20101b58); /* the flush routine adds it back */
        }
    }

  return g_fb;
}

static void draw_char(volatile uint16_t *fb, int px, int py, int ch,
                      uint16_t color)
{
  int x;
  int y;

  if (ch <= ' ' || ch > '~')
    {
      return;
    }

  for (y = 0; y < FONT_H; y++)
    {
      for (x = 0; x < FONT_W; x++)
        {
          if (g_font[ch - 32][y] & (1 << (FONT_W - 1 - x)))
            {
              fb[(py + y) * W + px + x] = color;
            }
        }
    }
}

static void render(void)
{
  volatile uint16_t *fb = (volatile uint16_t *)framebuffer();
  int r;
  int c;
  int y;

  for (y = 0; y < H * W; y++)
    {
      fb[y] = 0;
    }

  for (r = 0; r < ROWS; r++)
    {
      for (c = 0; c < COLS; c++)
        {
          draw_char(fb, LEFT + c * FONT_W, TOP + r * FONT_H,
                    (unsigned char)g_text[r][c], 0xffff);
        }
    }

  for (c = 0; c < COLS && g_status[c] != 0; c++)
    {
      draw_char(fb, LEFT + c * FONT_W, 4, (unsigned char)g_status[c],
                0x07e0);
    }
}

/* Push the panel pixels out of the data cache by writing 256 KB of PSRAM
 * just above the NuttX RAM region (the same trick tested on the watch).
 */

static void evict(void)
{
  volatile uint32_t *spare = (volatile uint32_t *)0x3c300000;
  int i;

  for (i = 0; i < 256 * 1024 / 4; i += 4)
    {
      spare[i] = i;
    }

  __asm__ volatile("dsb\n isb" ::: "memory");
}

static void start_frame(void)
{
#ifndef CONFIG_SILK_QEMU
  render();
  evict();
  LCD_FLUSH(framebuffer());
#endif
  g_dirty = 0;
  g_busy = 1;
}

static void end_frame(void)
{
#ifndef CONFIG_SILK_QEMU
  REG(0x402001c4) = 0;
  LCD_FIFO(1);
  LCD_UNLOCK(0xb);
#endif
  g_busy = 0;
}

/* Busy-wait version, for the boot marks and crashes */

void silk_lcd_flush_now(void)
{
  volatile uint32_t i;
  if (g_busy)
    {
      end_frame();
    }

  start_frame();
  for (i = 0; i < 3000000; i++);
  end_frame();
}

/* The panel is refreshed from a kernel thread, never from an interrupt:
 * the firmware routines were only ever exercised from thread mode.
 */

int silk_lcd_thread(int argc, char *argv[])
{
  clock_t shown = 0;

  for (; ; )
    {
      clock_t now = clock_systime_ticks();
      if (g_dirty || now - shown >= TICK_PER_SEC / 2)
        {
          shown = now;
          snprintf(g_status, sizeof(g_status), "ticks %lu",
                   (unsigned long)now);
#ifdef CONFIG_SILK_QEMU
          semi_puts("[lcd] ");
          semi_puts(g_status);
          semi_puts("\n");
#endif
          start_frame();
          usleep(150000);
          end_frame();
        }

      usleep(30000);
    }

  return 0;
}

#ifdef CONFIG_SILK_QEMU
static void semi_putc(char c)
{
  register int r0 __asm__("r0") = 3; /* SYS_WRITEC */
  register const char *r1 __asm__("r1") = &c;
  __asm__ volatile("bkpt 0xab" :: "r"(r0), "r"(r1) : "memory");
}

static void semi_puts(const char *s)
{
  while (*s)
    {
      semi_putc(*s++);
    }
}
#endif

void silk_lcd_putc(int ch)
{
#ifdef CONFIG_SILK_QEMU
  semi_putc(ch);
#endif

  if (g_esc)                      /* swallow ANSI sequences */
    {
      g_esc = !((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'));
      return;
    }

  if (ch == 27)
    {
      g_esc = 1;
      return;
    }

  if (ch == '\r')
    {
      g_col = 0;
    }
  else if (ch == '\n' || (ch >= ' ' && g_col >= COLS))
    {
      g_col = 0;
      if (++g_row >= ROWS)
        {
          g_row = ROWS - 1;
          memmove(g_text, g_text[1], (ROWS - 1) * COLS);
          memset(g_text[ROWS - 1], 0, COLS);
        }
    }

  if (ch >= ' ' && ch <= '~')
    {
      g_text[g_row][g_col++] = ch;
    }

  g_dirty = 1;
}

void up_putc(int ch)
{
  silk_lcd_putc(ch);
  if (ch == '\n')
    {
      silk_lcd_flush_now();
    }
}

/* Boot breadcrumb: write a line and push it to the panel right away */

void silk_note(const char *s)
{
  uint32_t primask;
  __asm__ volatile("mrs %0, primask\n cpsid i" : "=r"(primask) :: "memory");
  while (*s)
    {
      silk_lcd_putc(*s++);
    }

  silk_lcd_flush_now();
  silk_lcd_putc('\n');
  __asm__ volatile("msr primask, %0" :: "r"(primask) : "memory");
}
