#include "M_switch.hpp"
#include "hardware/gpio.h"

M_switch::M_switch(int pin_number) : pin(pin_number), button_pressed(false), on(false) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
}

void M_switch::check() {
  if (gpio_get(pin)==false && !button_pressed) {
    button_pressed = true;
    on = !on;
  } else if (gpio_get(pin)==true && button_pressed) {
    button_pressed = false;
  }
}
