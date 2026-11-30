#include <nuttx/config.h>
#include <nuttx/board.h>
#include <nuttx/kthread.h>

void silk_note(const char *s);
int silk_lcd_thread(int argc, char *argv[]);

#ifdef CONFIG_BOARD_LATE_INITIALIZE
void board_late_initialize(void)
{
  silk_note("4 board");
  silk_note("SilkOS: NuttX / Fit3");
  kthread_create("silklcd", 200, 4096, silk_lcd_thread, NULL);
}
#endif

#ifdef CONFIG_BOARDCTL
int board_app_initialize(uintptr_t arg)
{
  return 0;
}
#endif
