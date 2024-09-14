#include "M_callback_button.hpp"
#include "hardware/gpio.h"

M_callback_button::M_callback_button(uint pin_number): pin(pin_number){
  gpio_init(pin);
  gpio_set_dir(pin, GPIO_IN);
  gpio_pull_up(pin);

  irq_set_priority(pin, 2);
  gpio_set_irq_enabled(pin, GPIO_IRQ_EDGE_FALL, true);
}
