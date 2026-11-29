#include <nuttx/config.h>
#include <nuttx/board.h>

#ifdef CONFIG_BOARDCTL
int board_app_initialize(uintptr_t arg)
{
  return 0;
}
#endif
