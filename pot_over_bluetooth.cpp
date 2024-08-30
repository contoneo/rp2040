#include <stdio.h>
#include "pico/stdlib.h"
#include "M_callback_button.hpp"

void button_pressed() {
  printf("Button was pressed!\n");
}


int main()
{
    const uint bl_conn_pin = 15;
    stdio_init_all();

    gpio_init(bl_conn_pin);
    gpio_set_dir(bl_conn_pin, GPIO_IN);
    M_callback_button at_per_uart(15, button_pressed);

    while (true) {
        sleep_ms(1000);
    }
}
