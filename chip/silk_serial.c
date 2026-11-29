/* /dev/console: output goes to the panel, there is no input yet (no touch driver). */
#include <nuttx/config.h>
#include <errno.h>
#include <stdbool.h>
#include <nuttx/serial/serial.h>
#include "arm_internal.h"
#include "chip.h"

#ifdef USE_SERIALDRIVER
static int  s_setup(struct uart_dev_s *dev) { return 0; }
static void s_shutdown(struct uart_dev_s *dev) { }
static int  s_attach(struct uart_dev_s *dev) { return 0; }
static void s_detach(struct uart_dev_s *dev) { }
static int  s_ioctl(struct file *filep, int cmd, unsigned long arg) { return -ENOTTY; }
static int  s_receive(struct uart_dev_s *dev, unsigned int *status) { *status = 0; return 0; }
static void s_rxint(struct uart_dev_s *dev, bool enable) { }
static bool s_rxavailable(struct uart_dev_s *dev) { return false; }
static void s_send(struct uart_dev_s *dev, int ch) { silk_lcd_putc(ch); }
static void s_txint(struct uart_dev_s *dev, bool enable)
{
  if (enable)
    {
      irqstate_t flags = enter_critical_section();
      uart_xmitchars(dev);
      leave_critical_section(flags);
    }
}

static bool s_txready(struct uart_dev_s *dev) { return true; }

static const struct uart_ops_s g_ops =
{
  .setup       = s_setup,
  .shutdown    = s_shutdown,
  .attach      = s_attach,
  .detach      = s_detach,
  .ioctl       = s_ioctl,
  .receive     = s_receive,
  .rxint       = s_rxint,
  .rxavailable = s_rxavailable,
  .send        = s_send,
  .txint       = s_txint,
  .txready     = s_txready,
  .txempty     = s_txready,
};

static char g_rx[16];
static char g_tx[256];

static uart_dev_t g_console =
{
  .isconsole = true,
  .recv      = { .size = sizeof(g_rx), .buffer = g_rx },
  .xmit      = { .size = sizeof(g_tx), .buffer = g_tx },
  .ops       = &g_ops,
};

void arm_serialinit(void)
{
  uart_register("/dev/console", &g_console);
}
#endif
