#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/time.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#include "M_uart.hpp"

#define BAUD_RATE 115200  //tx - jdy-08
//#define BAUD_RATE 9600    //rx - jdy-23

M_uart::M_uart(uart_inst_t *uarti, int tx, int rx) :
    uart_id(uarti), tx_pin(tx), rx_pin(rx),
    head(0), tail(0), rx_index(0), last_rx_us(0) {
  instance = this;
  uart_irq = (uart_id == uart0) ? UART0_IRQ : UART1_IRQ;

  uart_init(uart_id, BAUD_RATE);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);

  // Enable the UART interrupt
  irq_set_exclusive_handler(uart_irq, trampoline_callback);
  irq_set_enabled(uart_irq, true);
  uart_set_irq_enables(uart_id, true, false);  // Enable RX interrupt, disable TX interrupt
}

M_uart* M_uart::instance = nullptr;

void M_uart::trampoline_callback() {
  instance->m_uart_read_queue();
}

// Interrupt context: drain whatever the FIFO holds, then return. Nothing here
// waits for a terminator, so unframed data can no longer stall the handler.
void M_uart::m_uart_read_queue() {
  while (uart_is_readable(uart_id)) {
    char c_in = uart_getc(uart_id);
    last_rx_us = time_us_64();

    if (c_in == '\r'){continue;}
    if (c_in == '\n'){commit_line(); continue;}

    if (rx_index >= LINE_MAX - 1){commit_line();}  // line full: publish, keep reading
    lines[head][rx_index++] = c_in;
  }
}

// Publishes the line being assembled. Callers must either be the ISR or hold
// interrupts off. A full queue drops the new line rather than corrupting older ones.
void M_uart::commit_line() {
  if (rx_index == 0){return;}

  lines[head][rx_index] = '\0';
  rx_index = 0;

  size_t next = (head + 1) % QUEUE_LEN;
  if (next == tail){return;}
  head = next;
}

bool M_uart::read_line(char* out, size_t out_size) {
  if (head == tail) {
    // Nothing framed is queued, so flush a payload that stopped mid-line.
    uint32_t save = save_and_disable_interrupts();
    if (rx_index > 0 && time_us_64() - last_rx_us >= IDLE_FLUSH_US){commit_line();}
    restore_interrupts(save);

    if (head == tail){return false;}
  }

  size_t t = tail;
  size_t i = 0;
  while (lines[t][i] != '\0' && i + 1 < out_size) {
    out[i] = lines[t][i];
    i++;
  }
  out[i] = '\0';

  tail = (t + 1) % QUEUE_LEN;
  return true;
}

void M_uart::write(const char* val){
  if (val == nullptr){return;}
  printf("\n%s", val);
  uart_puts(uart_id, val);
}

void M_uart::write_line(const char* val){
  if (val == nullptr){return;}
  write(val);
  uart_putc_raw(uart_id, '\n');
}
