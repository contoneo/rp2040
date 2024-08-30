#include "hardware/uart.h"

#ifndef M_UART_HPP
#define M_UART_HPP

class M_uart {
public:
    M_uart(uart_inst_t *uart, void (*callback_function)(char*));  // Constructor
    // ~M_uart(); // Destructor
    void write(const char*);

private:
    static M_uart* instance;
    static void trampoline_callback();
    void m_uart_read_queue();
    void (*cllbck_read_queue)(char*);

    uart_inst_t *uart_id;
    const int tx_pin;
    const int rx_pin;
    size_t buffer_size;
    char *buffer;
};

#endif
