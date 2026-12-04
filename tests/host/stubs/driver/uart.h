#pragma once
#include <cstddef>
#include <cstdint>
typedef int esp_err_t; typedef int uart_port_t;
#define ESP_OK 0
#define UART_NUM_1 1
#define UART_DATA_8_BITS 0
#define UART_PARITY_DISABLE 0
#define UART_STOP_BITS_1 0
#define UART_HW_FLOWCTRL_DISABLE 0
#define UART_SCLK_DEFAULT 0
#define UART_PIN_NO_CHANGE -1
#define UART_MODE_RS485_HALF_DUPLEX 1
struct uart_config_t { int baud_rate, data_bits, parity, stop_bits, flow_ctrl, rx_flow_ctrl_thresh, source_clk; };
inline const char *esp_err_to_name(esp_err_t) { return "err"; }
inline esp_err_t uart_driver_install(int, int, int, int, void *, int) { return 0; }
inline esp_err_t uart_param_config(int, const uart_config_t *) { return 0; }
inline esp_err_t uart_set_pin(int, int, int, int, int) { return 0; }
inline esp_err_t uart_set_mode(int, int) { return 0; }
inline esp_err_t uart_flush_input(int) { return 0; }
inline int uart_write_bytes(int, const void *, size_t n) { return (int) n; }
inline esp_err_t uart_wait_tx_done(int, int) { return 0; }
inline esp_err_t uart_get_buffered_data_len(int, size_t *n) { *n = 0; return 0; }
inline int uart_read_bytes(int, void *, size_t, int) { return 0; }
