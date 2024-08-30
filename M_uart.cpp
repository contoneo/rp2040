#include <cstdlib>  // For malloc
#include "pico/stdlib.h"
#include "hardware/uart.h"

#include "M_uart.hpp"


#define BAUD_RATE 115200  //tx - jdy-08
//#define BAUD_RATE 9600    //rx - jdy-23

M_uart::M_uart(uart_inst_t *uarti) : var_uart(uarti), tx_pin(20), rx_pin(21), buffer_size(100) {
  uart_init(var_uart, BAUD_RATE);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  
  buffer = (char*)malloc(sizeof(char) * buffer_size);
}


char* M_uart::m_uart_read_queue() {
    if (!uart_is_readable(var_uart)){
      return nullptr;
    }

    size_t index = 0;
    while (index < buffer_size - 1 && uart_is_readable(var_uart)) {
        buffer[index++] = uart_getc(var_uart);
    }
    buffer[index] = '\0';
    return buffer;
}
