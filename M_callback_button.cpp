#include "M_callback_button.hpp"
#include "hardware/gpio.h"

M_callback_button::M_callback_button(uint pin_number): pin(pin_number){
  gpio_init(pin);
  gpio_set_dir(pin, GPIO_IN);
  gpio_pull_up(pin);

  // No irq_set_priority here: it takes an IRQ number, not a pin number, so
  // passing the pin retargeted an unrelated interrupt. Every GPIO edge goes
  // through IO_IRQ_BANK0, whose priority M_connection sets once.
  gpio_set_irq_enabled(pin, GPIO_IRQ_EDGE_FALL, true);
}
