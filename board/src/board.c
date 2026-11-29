#include <nuttx/config.h>
#include <nuttx/board.h>
#include <syslog.h>
#include <stdio.h>

#ifdef CONFIG_BOARD_LATE_INITIALIZE
void board_late_initialize(void)
{
}
#endif

#ifdef CONFIG_BOARDCTL
int board_app_initialize(uintptr_t arg)
{
  return 0;
}
#endif
