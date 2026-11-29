#include <nuttx/config.h>
#include <nuttx/board.h>
#include <syslog.h>

void silk_note(const char *s);

#ifdef CONFIG_BOARD_LATE_INITIALIZE
void board_late_initialize(void)
{
  silk_note("4 board");
  silk_note("SilkOS: NuttX / Fit3");
}
#endif

#ifdef CONFIG_BOARDCTL
int board_app_initialize(uintptr_t arg)
{
  return 0;
}
#endif
