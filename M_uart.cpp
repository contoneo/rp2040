#include <stdio.h>
#include <cstring>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/sync.h"

#include "M_uart.hpp"

#define BAUD_RATE 115200  //tx - jdy-08
//#define BAUD_RATE 9600    //rx - jdy-23

M_uart::M_uart(uart_inst_t *uarti, int tx, int rx) :
    uart_id(uarti), tx_pin(tx), rx_pin(rx),
    head(0), tail(0), dropped(0), partial_index(0) {
  instance = this;
  partial[0] = '\0';

  uart_init(uart_id, BAUD_RATE);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);

  // Enable the UART interrupt last: everything the ISR touches is already initialised.
  const uint irq_num = (uart_id == uart0) ? UART0_IRQ : UART1_IRQ;
  irq_set_exclusive_handler(irq_num, trampoline_callback);
  irq_set_enabled(irq_num, true);
  uart_set_irq_enables(uart_id, true, false);  // Enable RX interrupt, disable TX interrupt
}

M_uart* M_uart::instance = nullptr;

void M_uart::trampoline_callback() {
  instance->m_uart_read_queue();
}

// ISR context. Drains whatever the FIFO holds and returns — never waits for
// more bytes, and never calls anything that can block.
void M_uart::m_uart_read_queue() {
  while (uart_is_readable(uart_id)) {
    char c_in = uart_getc(uart_id);

    if (c_in == '\r'){continue;}
    if (c_in == '\n'){ flush_partial(); continue; }

    partial[partial_index++] = c_in;

    // Buffer full: flush what we have as its own line rather than discarding
    // the tail. A line longer than LINE_MAX-1 arrives as consecutive chunks.
    if (partial_index == LINE_MAX - 1){ flush_partial(); }
  }
}

// ISR context. Terminate the accumulated line, publish it, and reset.
// Empty lines (a stray "\n\n") are swallowed rather than queued.
void M_uart::flush_partial() {
  partial[partial_index] = '\0';
  if (partial_index > 0){ push_line(); }
  partial_index = 0;
}

// ISR context. Single producer, so only `head` moves here.
void M_uart::push_line() {
  uint8_t next = (uint8_t)((head + 1) % QUEUE_LEN);
  if (next == tail) {          // queue full: drop the new line, keep the backlog
    dropped++;
    return;
  }
  strcpy(lines[head], partial);
  __dmb();                     // publish the payload before the index
  head = next;
}

// Main context. Single consumer, so only `tail` moves here.
bool M_uart::pop_line(char* out, size_t out_size) {
  if (tail == head){ return false; }

  strncpy(out, lines[tail], out_size - 1);
  out[out_size - 1] = '\0';
  __dmb();                     // finish reading the payload before freeing the slot
  tail = (uint8_t)((tail + 1) % QUEUE_LEN);
  return true;
}

void M_uart::write(const char* val){
#ifndef SEEED_XIAO_RP2040
  printf("\n%s", val);
#endif
  uart_puts(uart_id, val);
}
