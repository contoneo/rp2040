#include "hardware/uart.h"

#ifndef M_UART_HPP
#define M_UART_HPP

class M_uart {
public:
    M_uart(uart_inst_t *uart);  // Constructor
    // ~M_uart(); // Destructor

    char* m_uart_read_queue();
private:
    uart_inst_t *var_uart;
    const int tx_pin;
    const int rx_pin;
    size_t buffer_size;
    char *buffer;
};

#endif
