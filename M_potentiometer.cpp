#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "M_potentiometer.hpp"

M_potentiometer::M_potentiometer(int potPin) : potValue(0), set_pot(0), repetitions(0), req_repetitions(0) {
  adc_init();
  adc_gpio_init(potPin);
  adc_select_input(0);
}

int M_potentiometer::get_pot_value(){
  potValue = 1 + (adc_read() * 8) / 4095;  // 7 = max_out - min_out

  if (potValue!=set_pot && repetitions>=req_repetitions) {
  //if (potValue<=set_pot+1 || potValue>=set_pot-1) {
    set_pot = potValue;
    repetitions = 0;
    return potValue;
  //}
  } else if (potValue!=set_pot && repetitions<req_repetitions) {
    repetitions++;
  } else if (potValue==set_pot && repetitions!=0) {
    repetitions = 0;
  }
  return 0;
}
