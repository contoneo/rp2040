#ifndef M_UART_HPP
#define M_UART_HPP

#include "hardware/uart.h"

// UART line reader. Takes uart0 or uart1 (whichever the caller wires up) and
// picks the matching IRQ line itself.
//
// The RX interrupt is a pure producer: it drains the hardware FIFO into a
// single-producer/single-consumer ring of completed lines and returns. All
// parsing happens in main context via pop_line(), so nothing that blocks
// (printf, sscanf, waiting on a pin) ever runs at interrupt priority.
class M_uart {
public:
    static constexpr size_t LINE_MAX = 64;

    M_uart(uart_inst_t *uart, int tx, int rx);
    void write(const char*);

    // Main context only. Copies the oldest queued line into out and returns
    // true, or returns false when the queue is empty.
    bool pop_line(char* out, size_t out_size);

    // Lines discarded because the queue was full (diagnostic).
    uint32_t dropped_lines() const { return dropped; }

private:
    static constexpr size_t QUEUE_LEN = 8;

    uart_inst_t *uart_id;
    const int tx_pin;
    const int rx_pin;

    char lines[QUEUE_LEN][LINE_MAX];
    volatile uint8_t head;      // producer index, ISR only
    volatile uint8_t tail;      // consumer index, main only
    volatile uint32_t dropped;

    char partial[LINE_MAX];     // line under construction, ISR only
    size_t partial_index;

    static M_uart* instance;
    static void trampoline_callback();
    void m_uart_read_queue();
    void flush_partial();
    void push_line();
};

#endif
