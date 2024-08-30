#include <stdio.h>
#include "pico/stdlib.h"
#include "M_potentiometer.hpp"

int main()
{
    const uint bl_conn_pin = 15;
    stdio_init_all();

    gpio_init(bl_conn_pin);
    gpio_set_dir(bl_conn_pin, GPIO_IN);
    M_potentiometer pot(26);

    while (true) {
        int res = pot.get_pot_value();
        if (res != 0){
            printf("%u", res);
        }
    }
}
