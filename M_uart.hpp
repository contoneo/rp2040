#include "hardware/uart.h"
#include "M_connection.hpp"

#ifndef M_UART_HPP
#define M_UART_HPP

class M_uart {
public:
    typedef void (M_connection::*FunctionPointer)(char*);

    M_uart(uart_inst_t *uart, int tx, int rx);
    // ~M_uart(); // Destructor
    void write(const char*);
    void set_buffer_process(FunctionPointer fp, M_connection* instance);
    
private:
    uart_inst_t *uart_id;
    const int tx_pin;
    const int rx_pin;

    size_t buffer_size;
    char *buffer;
    static M_uart* instance;
    static void trampoline_callback();
    void m_uart_read_queue();

    FunctionPointer funcPtr;
    M_connection* connection_instance;
    void call_buffer_process(char*);
};

#endif
