#include <stddef.h>
#include "pico/types.h"
#include "hardware/uart.h"

#ifndef M_UART_HPP
#define M_UART_HPP

class M_uart {
public:
    M_uart(uart_inst_t *uart, int tx, int rx);
    // ~M_uart(); // Destructor

    // Sends the string verbatim. AT commands go out this way: the JDY-08 takes
    // them unterminated, so nothing must be appended.
    void write(const char*);
    // Sends a payload framed with '\n', so the far end can split the stream back
    // into messages instead of guessing from timing.
    void write_line(const char*);

    // Called from the main loop. Copies the oldest complete line into out and
    // returns true, or returns false when nothing is pending. Never blocks.
    bool read_line(char* out, size_t out_size);

    static const size_t LINE_MAX = 100;

private:
    static const size_t QUEUE_LEN = 8;
    // Transparent payload arrives with no terminator, so a line that has stayed
    // quiet this long is treated as finished and published as-is.
    static const uint64_t IDLE_FLUSH_US = 20000;

    uart_inst_t *uart_id;
    uint uart_irq;
    const int tx_pin;
    const int rx_pin;

    // Single producer (the ISR, moving head) / single consumer (read_line, tail).
    char lines[QUEUE_LEN][LINE_MAX];
    volatile size_t head;
    volatile size_t tail;
    volatile size_t rx_index;
    volatile uint64_t last_rx_us;

    static M_uart* instance;
    static void trampoline_callback();
    void m_uart_read_queue();
    void commit_line();
};

#endif
