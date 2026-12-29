#include "smartgen_hsc941.h"
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"
#include "esphome/core/hal.h"
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <esp_timer.h>
#include <fcntl.h>
#include <lwip/netdb.h>
#include <lwip/sockets.h>
#include <unistd.h>

#ifdef USE_NETWORK
#include "esphome/components/network/util.h"
#endif

#include <esp_rom_sys.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace esphome {
namespace smartgen_hsc941 {

static const char *const TAG = "smartgen_hsc941";

// Modbus function codes
static const uint8_t FC_READ_COILS = 0x01;
static const uint8_t FC_READ_HOLDING_REGISTERS = 0x03;
static const uint8_t FC_WRITE_SINGLE_COIL = 0x05;
static const uint8_t FC_WRITE_SINGLE_REGISTER = 0x06;

// Timing constants
static const uint32_t RESPONSE_TIMEOUT_MS = 500;
static const uint32_t INTER_FRAME_DELAY_MS = 5;
static const uint32_t TX_SETTLE_US = 200;

// TCP timing. The response timeout (tcp_response_timeout_ms_, 5 s by default)
// is much longer than the serial one: the gateway's own line timeout (about
// 1 s), requests queued ahead of ours and a slow WiFi module all sit inside
// it. Giving up early means closing the connection mid-request, and a gateway
// that misses that close keeps the slot. Connect is kept short so a web
// command waiting on the bus isn't starved by one unreachable-gateway attempt.
static const uint32_t TCP_CONNECT_TIMEOUT_MS = 1500;
static const uint32_t TCP_SEND_TIMEOUT_MS = 1000;
// Modbus TCP: reconnect only after this many reply timeouts in a row. A late
// reply to an earlier request is recognised by its transaction id and
// skipped, so one slow answer is no reason to drop the connection.
static const uint8_t MBAP_TIMEOUTS_BEFORE_RECONNECT = 3;
// On a clean close, how long to wait for the peer's own FIN.
static const uint32_t TCP_CLOSE_LINGER_MS = 200;

// Largest Modbus RTU frame (address + PDU + CRC)
static const size_t RTU_MAX_FRAME = 256;

// Async coil-write queue: main-loop callers enqueue these; the poll task drains
// them and performs the (blocking) write off the main loop.
struct CoilWriteCmd {
  uint16_t coil_address;
  bool value;
};
static const UBaseType_t COIL_WRITE_QUEUE_LEN = 8;

// What each update cycle reads
static const uint16_t POLL_COIL_START = 0;
static const uint16_t POLL_COIL_COUNT = 88;                    // coils 0-87
static const uint16_t POLL_REG_START = 0x0007;
static const uint16_t POLL_REG_COUNT = 0x0041 - 0x0007 + 1;    // 59 registers

// ============================================================
//  SmartgenButton implementation
// ============================================================
void SmartgenButton::press_action() {
  if (this->parent_ != nullptr) {
    // Button presses run on the main loop — queue the write so it goes out on
    // the background poll task instead of stalling the loop for up to ~2.5 s.
    ESP_LOGI(TAG, "Button pressed: queuing coil %u = ON", this->coil_address_);
    this->parent_->queue_coil_write(this->coil_address_, true);
  }
}

// ============================================================
//  CRC-16 (Modbus)
// ============================================================
uint16_t SmartgenHSC941::crc16_(const uint8_t *data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= (uint16_t) data[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

// ============================================================
//  UART Initialization
// ============================================================
bool SmartgenHSC941::init_uart_() {
  this->uart_port_ = static_cast<uart_port_t>(this->uart_num_);

  uart_config_t uart_config = {};
  uart_config.baud_rate = (int) this->baud_rate_;
  uart_config.data_bits = UART_DATA_8_BITS;
  uart_config.parity = UART_PARITY_DISABLE;
  uart_config.stop_bits = UART_STOP_BITS_1;
  uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  uart_config.rx_flow_ctrl_thresh = 0;
  uart_config.source_clk = UART_SCLK_DEFAULT;

  ESP_LOGD(TAG, "Configuring UART%d: TX=%d, RX=%d, baud=%u",
           this->uart_num_, this->tx_pin_, this->rx_pin_, this->baud_rate_);

  esp_err_t err;

  // In RS485 hardware mode, configure RX pin with pull-up before UART takes it over.
  // Required for SP3485-style transceivers whose receiver output floats without it.
  if (this->rs485_hw_mode_ && this->rx_pin_ >= 0) {
    gpio_config_t io_conf = {};
    io_conf.pin_bit_mask = (1ULL << this->rx_pin_);
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&io_conf);
    ESP_LOGD(TAG, "RX pin %d configured with pull-up for RS485", this->rx_pin_);
  }

  // Install driver first (matches working RS485 init order for P4)
  err = uart_driver_install(this->uart_port_, 256, 256, 0, nullptr, 0);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_driver_install failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return false;
  }

  err = uart_param_config(this->uart_port_, &uart_config);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_param_config failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return false;
  }

  err = uart_set_pin(this->uart_port_, this->tx_pin_, this->rx_pin_,
                     UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return false;
  }

  // Configure RS485 mode
  if (this->rs485_hw_mode_) {
    // Hardware RS485: use collision-detection mode which works on boards with
    // built-in RS485 transceivers that handle direction control automatically
    // (e.g. ESP32-P4 Waveshare). This mode suppresses TX echo on the RX line.
    err = uart_set_mode(this->uart_port_, UART_MODE_RS485_HALF_DUPLEX);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "uart_set_mode RS485 failed: %s", esp_err_to_name(err));
      this->mark_failed();
      return false;
    }
    // Start with an empty RX buffer
    uart_flush_input(this->uart_port_);
    ESP_LOGI(TAG, "RS485 hardware half-duplex mode enabled");
  } else if (this->flow_control_pin_ >= 0) {
    // Software flow control: manually toggle a GPIO pin for DE/RE direction.
    gpio_config_t io_conf = {};
    io_conf.pin_bit_mask = (1ULL << this->flow_control_pin_);
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&io_conf);
    this->set_flow_control_(false);  // Start in receive mode
  }

  ESP_LOGI(TAG, "UART%d initialized successfully", this->uart_num_);
  return true;
}

// ============================================================
//  Flow Control (RS485 direction)
// ============================================================
void SmartgenHSC941::set_flow_control_(bool transmit) {
  if (this->flow_control_pin_ >= 0) {
    gpio_set_level(static_cast<gpio_num_t>(this->flow_control_pin_), transmit ? 1 : 0);
    if (transmit) {
      esp_rom_delay_us(TX_SETTLE_US);
    }
  }
}

// ============================================================
//  Component Setup
// ============================================================
void SmartgenHSC941::setup() {
  this->main_task_ = xTaskGetCurrentTaskHandle();
  ESP_LOGCONFIG(TAG, "Setting up SmartGen HSC941...");
  // TCP transports connect lazily from the poll task once the network is up.
  if (!this->is_tcp_() && !this->init_uart_())
    return;  // init_uart_() already called mark_failed()

  this->bus_mutex_ = xSemaphoreCreateMutex();
  this->poll_mutex_ = xSemaphoreCreateMutex();
  if (!this->bus_mutex_ || !this->poll_mutex_) {
    ESP_LOGE(TAG, "Failed to create mutexes");
    this->mark_failed();
    return;
  }

  // Queue for async coil writes drained by the poll task (see queue_coil_write)
  this->coil_write_queue_ = xQueueCreate(COIL_WRITE_QUEUE_LEN, sizeof(CoilWriteCmd));
  if (!this->coil_write_queue_) {
    ESP_LOGW(TAG, "Failed to create coil write queue — writes will run synchronously");
  }

  // Outcomes of coil writes, handed back to the main loop for the callbacks
  this->coil_result_queue_ = xQueueCreate(COIL_WRITE_QUEUE_LEN, sizeof(CoilWriteCmd));

  // Create background polling task (runs Modbus I/O off the main loop). Not
  // pinned: any core will do, and pinning to core 1 fails on single-core chips.
  BaseType_t ret = xTaskCreatePinnedToCore(
      poll_task_func_, "modbus_poll", 6144, this,
      1,  // priority (same as the main loop; it only runs while blocked on I/O)
      &this->poll_task_,
      tskNO_AFFINITY
  );
  if (ret != pdPASS) {
    ESP_LOGW(TAG, "Failed to create poll task — falling back to synchronous polling");
    this->poll_task_ = nullptr;
  } else {
    ESP_LOGI(TAG, "Background Modbus polling task started");
  }
}

void SmartgenHSC941::dump_config() {
  ESP_LOGCONFIG(TAG, "SmartGen HSC941:");
  ESP_LOGCONFIG(TAG, "  Address: %u", this->address_);
  LOG_UPDATE_INTERVAL(this);
  if (this->is_tcp_()) {
    ESP_LOGCONFIG(TAG, "  Transport: %s", this->transport_ == TRANSPORT_TCP ? "Modbus TCP" : "Modbus RTU over TCP");
    ESP_LOGCONFIG(TAG, "  Host: %s:%u", this->host_.c_str(), this->port_);
    return;
  }
  ESP_LOGCONFIG(TAG, "  Baud Rate: %u", this->baud_rate_);
  ESP_LOGCONFIG(TAG, "  TX Pin: %d", this->tx_pin_);
  ESP_LOGCONFIG(TAG, "  RX Pin: %d", this->rx_pin_);
  ESP_LOGCONFIG(TAG, "  UART Num: %d", this->uart_num_);
  if (this->rs485_hw_mode_)
    ESP_LOGCONFIG(TAG, "  RS485: Hardware half-duplex mode");
  else if (this->flow_control_pin_ >= 0)
    ESP_LOGCONFIG(TAG, "  Flow Control Pin: %d", this->flow_control_pin_);
  else
    ESP_LOGCONFIG(TAG, "  Flow Control: Auto (no DE/RE pin)");
}

// ============================================================
//  TCP transport (Modbus TCP / RTU-over-TCP to a gateway or proxy)
// ============================================================
static inline uint32_t now_ms() { return (uint32_t)(esp_timer_get_time() / 1000); }

// Waits until the socket is readable (or writable). Returns false on timeout.
static bool socket_wait(int sock, bool for_write, uint32_t timeout_ms) {
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(sock, &fds);
  struct timeval tv;
  tv.tv_sec = timeout_ms / 1000;
  tv.tv_usec = (timeout_ms % 1000) * 1000;
  int rc = select(sock + 1, for_write ? nullptr : &fds, for_write ? &fds : nullptr, nullptr, &tv);
  return rc > 0;
}

void SmartgenHSC941::tcp_close_() {
  if (this->sock_ < 0)
    return;
  // Close cleanly: send our FIN, then read until the peer's (or a short
  // timeout) so nothing unread turns the close into a reset. Some gateways
  // only free a client slot on a close they see properly.
  shutdown(this->sock_, SHUT_WR);
  const uint32_t start = now_ms();
  uint8_t scratch[64];
  for (;;) {
    const uint32_t elapsed = now_ms() - start;
    if (elapsed >= TCP_CLOSE_LINGER_MS || !socket_wait(this->sock_, false, TCP_CLOSE_LINGER_MS - elapsed))
      break;
    if (recv(this->sock_, scratch, sizeof(scratch), 0) <= 0)
      break;
  }
  close(this->sock_);
  this->sock_ = -1;
  this->mbap_timeouts_ = 0;
}

void SmartgenHSC941::on_shutdown() {
  if (!this->is_tcp_())
    return;
  this->shutting_down_ = true;
  // Wait for a transaction in progress to finish; close regardless after that.
  const bool locked = this->bus_mutex_ && xSemaphoreTake(this->bus_mutex_, pdMS_TO_TICKS(this->bus_mutex_timeout_ms_())) == pdTRUE;
  if (this->sock_ >= 0) {
    this->tcp_close_();             // sends FIN so the gateway frees the slot
    vTaskDelay(pdMS_TO_TICKS(50));  // let the last ACK leave before the restart
  }
  if (locked)
    xSemaphoreGive(this->bus_mutex_);
}

bool SmartgenHSC941::tcp_connect_() {
  if (this->shutting_down_)
    return this->fail_(LINK_GATEWAY_UNREACHABLE);
  if (this->sock_ >= 0)
    return true;

#ifdef USE_NETWORK
  if (!network::is_connected()) {
    ESP_LOGD(TAG, "Network not connected yet — skipping connect to %s:%u", this->host_.c_str(), this->port_);
    return this->fail_(LINK_NO_NETWORK);
  }
#endif

  struct addrinfo hints = {};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  char port_str[6];
  snprintf(port_str, sizeof(port_str), "%u", this->port_);

  struct addrinfo *res = nullptr;
  int rc = getaddrinfo(this->host_.c_str(), port_str, &hints, &res);
  if (rc != 0 || res == nullptr) {
    ESP_LOGW(TAG, "Could not resolve %s (error %d)", this->host_.c_str(), rc);
    if (res != nullptr)
      freeaddrinfo(res);
    return this->fail_(LINK_GATEWAY_UNREACHABLE);
  }

  int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
  if (sock < 0) {
    ESP_LOGW(TAG, "socket() failed: errno %d", errno);
    freeaddrinfo(res);
    return this->fail_(LINK_GATEWAY_UNREACHABLE);
  }

  // Non-blocking for the socket's whole life: every wait goes through select()
  // with an explicit timeout, so a dead peer can never hang the bus mutex.
  fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);

  rc = connect(sock, res->ai_addr, res->ai_addrlen);
  freeaddrinfo(res);
  if (rc != 0) {
    int err = errno;
    if (err == EINPROGRESS) {
      if (socket_wait(sock, true, TCP_CONNECT_TIMEOUT_MS)) {
        socklen_t len = sizeof(err);
        if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &len) != 0)
          err = errno;
      } else {
        err = ETIMEDOUT;
      }
    }
    if (err != 0) {
      ESP_LOGW(TAG, "Connect to %s:%u failed: errno %d", this->host_.c_str(), this->port_, err);
      close(sock);
      return this->fail_(LINK_GATEWAY_UNREACHABLE);
    }
  }

  int one = 1;
  setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
  setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &one, sizeof(one));

  this->sock_ = sock;
  ESP_LOGI(TAG, "Connected to %s:%u", this->host_.c_str(), this->port_);
  return true;
}

bool SmartgenHSC941::tcp_send_(const uint8_t *data, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    int n = send(this->sock_, data + sent, len - sent, 0);
    if (n > 0) {
      sent += n;
      continue;
    }
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) && socket_wait(this->sock_, true, TCP_SEND_TIMEOUT_MS))
      continue;
    ESP_LOGW(TAG, "TCP send failed (errno %d) — closing connection", errno);
    this->tcp_close_();
    return this->fail_(LINK_GATEWAY_UNREACHABLE);
  }
  return true;
}

int SmartgenHSC941::tcp_recv_(uint8_t *data, size_t max_len, uint32_t timeout_ms) {
  if (!socket_wait(this->sock_, false, timeout_ms))
    return 0;
  int n = recv(this->sock_, data, max_len, 0);
  if (n > 0)
    return n;
  if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
    return 0;
  ESP_LOGW(TAG, "TCP connection lost (%s) — closing", n == 0 ? "closed by peer" : "recv error");
  this->tcp_close_();
  this->txn_error_ = LINK_GATEWAY_UNREACHABLE;
  return -1;
}

bool SmartgenHSC941::tcp_recv_exact_(uint8_t *data, size_t len, uint32_t start_ms, uint32_t timeout_ms) {
  size_t got = 0;
  while (got < len) {
    uint32_t elapsed = now_ms() - start_ms;
    if (elapsed >= timeout_ms)
      return false;
    int n = this->tcp_recv_(data + got, len - got, timeout_ms - elapsed);
    if (n < 0)
      return false;
    got += n;
  }
  return true;
}

// Discards anything already buffered (a late reply to a request we gave up on)
// and notices a connection the peer has closed since the last transaction.
void SmartgenHSC941::tcp_drain_() {
  uint8_t scratch[32];
  while (this->sock_ >= 0) {
    int n = recv(this->sock_, scratch, sizeof(scratch), 0);
    if (n > 0)
      continue;
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
      return;
    ESP_LOGD(TAG, "TCP connection was closed — reconnecting");
    this->tcp_close_();
  }
}

// ============================================================
//  Send a request and receive its response (any transport)
// ============================================================
bool SmartgenHSC941::send_and_receive_(const uint8_t *request, size_t req_len,
                                        uint8_t *response, size_t *resp_len,
                                        size_t expected_len, uint32_t timeout_ms) {
  *resp_len = 0;
  this->txn_error_ = LINK_OK;

  // Acquire bus mutex — prevents poll/command collision across tasks
  if (this->bus_mutex_ && xSemaphoreTake(this->bus_mutex_, pdMS_TO_TICKS(this->bus_mutex_timeout_ms_())) != pdTRUE) {
    ESP_LOGW(TAG, "Bus mutex timeout — another transaction in progress");
    return this->fail_(LINK_BUSY);
  }

  bool success;
  if (this->transport_ == TRANSPORT_TCP) {
    success = this->transact_mbap_(request, req_len, response, resp_len, expected_len, timeout_ms);
  } else {
    success = this->transact_rtu_(request, req_len, response, resp_len, expected_len, timeout_ms);
  }

  if (this->bus_mutex_) xSemaphoreGive(this->bus_mutex_);
  return success;
}

// ============================================================
//  Modbus RTU framing (CRC-16) — local UART or RTU-over-TCP
// ============================================================
bool SmartgenHSC941::transact_rtu_(const uint8_t *request, size_t req_len,
                                    uint8_t *response, size_t *resp_len,
                                    size_t expected_len, uint32_t timeout_override_ms) {
  uint8_t frame[RTU_MAX_FRAME];
  if (req_len + 2 > sizeof(frame) || expected_len + 2 > sizeof(frame) || expected_len < 3)
    return false;
  const uint8_t unit = request[0];  // frame[] is reused for the response

  memcpy(frame, request, req_len);
  uint16_t crc = crc16_(frame, req_len);
  frame[req_len] = crc & 0xFF;             // CRC LSB first
  frame[req_len + 1] = (crc >> 8) & 0xFF;  // CRC MSB

  const bool tcp = this->is_tcp_();
  const uint32_t timeout_ms =
      tcp ? std::max(timeout_override_ms, this->tcp_response_timeout_ms_)
          : (timeout_override_ms ? timeout_override_ms : RESPONSE_TIMEOUT_MS);

  if (tcp) {
    this->tcp_drain_();
    if (!this->tcp_connect_() || !this->tcp_send_(frame, req_len + 2))
      return false;
  } else {
    // Flush any stale data in RX buffer
    uart_flush_input(this->uart_port_);

    // Set to transmit mode
    this->set_flow_control_(true);

    int written = uart_write_bytes(this->uart_port_, frame, req_len + 2);
    if (written != (int) (req_len + 2)) {
      ESP_LOGW(TAG, "UART write failed: wrote %d of %zu bytes", written, req_len + 2);
      this->set_flow_control_(false);
      return false;
    }

    // Wait for transmission to complete
    esp_err_t err = uart_wait_tx_done(this->uart_port_, pdMS_TO_TICKS(100));
    if (err != ESP_OK) {
      ESP_LOGW(TAG, "uart_wait_tx_done failed: %s", esp_err_to_name(err));
    }

    // Switch to receive mode
    this->set_flow_control_(false);

    // In hardware RS485 mode, flush any TX echo bytes from the RX buffer
    if (this->rs485_hw_mode_) {
      uart_flush_input(this->uart_port_);
    }

    // Small inter-frame delay
    vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));
  }

  // Read the response frame (reusing frame[]) with timeout
  const size_t want = expected_len + 2;
  size_t total_read = 0;
  const uint32_t start_time = now_ms();

  while (total_read < want) {
    uint32_t elapsed = now_ms() - start_time;
    if (elapsed >= timeout_ms) {
      ESP_LOGW(TAG, "Response timeout after %zu bytes (expected %zu)", total_read, want);
      // A silent TCP peer may be a dead connection — start fresh next time.
      if (tcp)
        this->tcp_close_();
      return this->fail_(total_read == 0 ? LINK_NO_RESPONSE : LINK_BAD_RESPONSE);
    }

    if (tcp) {
      int n = this->tcp_recv_(frame + total_read, want - total_read, std::min<uint32_t>(timeout_ms - elapsed, 50));
      if (n < 0)
        return false;
      total_read += n;
    } else {
      size_t available = 0;
      uart_get_buffered_data_len(this->uart_port_, &available);
      if (available > 0) {
        size_t to_read = std::min(available, want - total_read);
        int read = uart_read_bytes(this->uart_port_, frame + total_read, to_read, pdMS_TO_TICKS(50));
        if (read > 0) {
          total_read += read;
        }
      } else {
        vTaskDelay(pdMS_TO_TICKS(1));
      }
    }

    // Detect a Modbus exception response early. An exception frame is 5 bytes
    // (addr, function|0x80, exception code, CRC16) and never reaches the
    // expected length, so without this check the loop stalls until the full
    // response timeout. Valid function codes never set the 0x80 bit.
    if (total_read >= 5 && (frame[1] & 0x80)) {
      uint16_t received_crc = (uint16_t)(frame[4] << 8) | frame[3];
      if (received_crc == crc16_(frame, 3)) {
        ESP_LOGW(TAG, "Modbus exception response: function=0x%02X, code=0x%02X", frame[1], frame[2]);
        return this->fail_(exception_error_(frame[2]));
      }
    }
  }

  // Verify CRC
  uint16_t received_crc = (uint16_t)(frame[total_read - 1] << 8) | frame[total_read - 2];
  uint16_t calculated_crc = crc16_(frame, total_read - 2);
  if (received_crc != calculated_crc) {
    ESP_LOGW(TAG, "CRC mismatch: received=0x%04X, calculated=0x%04X", received_crc, calculated_crc);
    return this->fail_(LINK_BAD_RESPONSE);
  }

  // Verify slave address
  if (frame[0] != unit) {
    ESP_LOGW(TAG, "Address mismatch: expected %u, got %u", unit, frame[0]);
    return this->fail_(LINK_BAD_RESPONSE);
  }

  memcpy(response, frame, expected_len);
  *resp_len = expected_len;
  return true;
}

// ============================================================
//  Modbus TCP framing (MBAP header, no CRC)
// ============================================================
bool SmartgenHSC941::transact_mbap_(const uint8_t *request, size_t req_len,
                                     uint8_t *response, size_t *resp_len,
                                     size_t expected_len, uint32_t timeout_override_ms) {
  const uint32_t timeout_ms = std::max(timeout_override_ms, this->tcp_response_timeout_ms_);
  // MBAP: transaction id (2), protocol id (2, always 0), length (2, counts the
  // unit id and the PDU), unit id (1). Our request already starts with the
  // unit id, so it follows the first six header bytes directly.
  uint8_t adu[6 + 16];
  if (req_len < 2 || req_len > 16 || expected_len < 3)
    return false;

  this->tcp_drain_();
  if (!this->tcp_connect_())
    return false;

  const uint16_t tid = ++this->transaction_id_;
  adu[0] = tid >> 8;
  adu[1] = tid & 0xFF;
  adu[2] = 0;
  adu[3] = 0;
  adu[4] = (req_len >> 8) & 0xFF;
  adu[5] = req_len & 0xFF;
  memcpy(adu + 6, request, req_len);
  if (!this->tcp_send_(adu, 6 + req_len))
    return false;

  const uint32_t start_time = now_ms();
  for (;;) {
    uint8_t header[7];
    if (!this->tcp_recv_exact_(header, sizeof(header), start_time, timeout_ms)) {
      if (this->sock_ >= 0) {
        ESP_LOGW(TAG, "Modbus TCP response timeout");
        // A peer that stays silent may be a dead connection — start fresh, but
        // not after one slow reply (see MBAP_TIMEOUTS_BEFORE_RECONNECT).
        if (++this->mbap_timeouts_ >= MBAP_TIMEOUTS_BEFORE_RECONNECT)
          this->tcp_close_();
        this->txn_error_ = LINK_GATEWAY_SILENT;
      }
      return false;
    }

    const uint16_t resp_tid = ((uint16_t) header[0] << 8) | header[1];
    const uint16_t protocol = ((uint16_t) header[2] << 8) | header[3];
    const uint16_t length = ((uint16_t) header[4] << 8) | header[5];
    // length covers the unit id + PDU; the smallest PDU is an exception (2 bytes)
    if (protocol != 0 || length < 3 || length > 254) {
      ESP_LOGW(TAG, "Invalid Modbus TCP header (protocol=%u, length=%u) — closing connection", protocol, length);
      this->tcp_close_();
      return false;
    }

    const size_t frame_len = length;  // unit id + PDU, same layout as response[]
    if (resp_tid != tid || frame_len > expected_len) {
      // Either a late reply to an earlier request (skip it and keep waiting for
      // ours) or a reply too long to be what we asked for. Both need the body
      // read off the stream to stay in sync.
      uint8_t scratch[32];
      size_t remaining = frame_len - 1;
      while (remaining > 0) {
        size_t chunk = std::min(remaining, sizeof(scratch));
        if (!this->tcp_recv_exact_(scratch, chunk, start_time, timeout_ms)) {
          this->tcp_close_();
          return false;
        }
        remaining -= chunk;
      }
      if (resp_tid != tid) {
        ESP_LOGD(TAG, "Discarding stale Modbus TCP response (transaction %u, expected %u)", resp_tid, tid);
        continue;
      }
      ESP_LOGW(TAG, "Modbus TCP response too long: %zu bytes (expected %zu)", frame_len, expected_len);
      return false;
    }

    response[0] = header[6];
    if (!this->tcp_recv_exact_(response + 1, frame_len - 1, start_time, timeout_ms)) {
      this->tcp_close_();
      return false;
    }
    *resp_len = frame_len;
    this->mbap_timeouts_ = 0;  // the gateway answered

    if (response[1] & 0x80) {
      ESP_LOGW(TAG, "Modbus exception response: function=0x%02X, code=0x%02X", response[1], response[2]);
      return this->fail_(exception_error_(response[2]));
    }
    if (response[0] != request[0]) {
      ESP_LOGW(TAG, "Address mismatch: expected %u, got %u", request[0], response[0]);
      return false;
    }
    if (frame_len != expected_len) {
      ESP_LOGW(TAG, "Modbus TCP response too short: %zu bytes (expected %zu)", frame_len, expected_len);
      return false;
    }
    return true;
  }
}

// ============================================================
//  Read Coils (Function Code 01H)
// ============================================================
bool SmartgenHSC941::read_coils_(uint16_t start_address, uint16_t quantity,
                                  uint8_t *coil_data, size_t *data_len) {
  uint8_t request[6];
  request[0] = this->address_;
  request[1] = FC_READ_COILS;
  request[2] = (start_address >> 8) & 0xFF;
  request[3] = start_address & 0xFF;
  request[4] = (quantity >> 8) & 0xFF;
  request[5] = quantity & 0xFF;

  // Response: address(1) + function(1) + byte_count(1) + data(N)
  uint8_t byte_count = (quantity + 7) / 8;
  size_t expected_len = 3 + byte_count;
  uint8_t response[64];
  size_t resp_len = 0;
  if (expected_len > sizeof(response))
    return false;

  if (!this->send_and_receive_(request, sizeof(request), response, &resp_len, expected_len)) {
    return false;
  }

  // Verify function code
  if (response[1] != FC_READ_COILS) {
    ESP_LOGW(TAG, "Unexpected function code in coil response: 0x%02X", response[1]);
    return false;
  }

  // Validate the device-reported byte count against what we requested before
  // copying — response[2] is device-controlled and must not overrun coil_data.
  if (response[2] != byte_count) {
    ESP_LOGW(TAG, "Coil byte count mismatch: expected %u, got %u", byte_count, response[2]);
    return false;
  }

  // Copy coil data
  *data_len = byte_count;
  memcpy(coil_data, &response[3], byte_count);

  return true;
}

// ============================================================
//  Read Holding Registers (Function Code 03H)
// ============================================================
bool SmartgenHSC941::read_holding_registers_from(uint8_t unit, uint16_t start_address, uint16_t quantity,
                                                 uint16_t *reg_data) {
  this->txn_error_ = LINK_OK;
  // Modbus allows at most 125 registers per FC03 request
  if (quantity == 0 || quantity > 125)
    return false;

  uint8_t request[6];
  request[0] = unit;
  request[1] = FC_READ_HOLDING_REGISTERS;
  request[2] = (start_address >> 8) & 0xFF;
  request[3] = start_address & 0xFF;
  request[4] = (quantity >> 8) & 0xFF;
  request[5] = quantity & 0xFF;

  // Response: address(1) + function(1) + byte_count(1) + data(2*N)
  size_t expected_len = 3 + (quantity * 2);
  uint8_t response[RTU_MAX_FRAME];
  size_t resp_len = 0;

  if (!this->send_and_receive_(request, sizeof(request), response, &resp_len, expected_len)) {
    return false;
  }

  if (response[1] != FC_READ_HOLDING_REGISTERS) {
    ESP_LOGW(TAG, "Unexpected function code in register response: 0x%02X", response[1]);
    return false;
  }

  // Validate the device-reported byte count against what we requested before
  // parsing — response[2] is device-controlled and gates how far we read into
  // the response buffer / write into reg_data.
  uint8_t byte_count = quantity * 2;
  if (response[2] != byte_count) {
    ESP_LOGW(TAG, "Register byte count mismatch: expected %u, got %u", byte_count, response[2]);
    return false;
  }

  // Parse register data (big-endian)
  for (uint16_t i = 0; i < quantity; i++) {
    reg_data[i] = ((uint16_t) response[3 + i * 2] << 8) | response[3 + i * 2 + 1];
  }

  return true;
}

// ============================================================
//  Write Single Coil (Function Code 05H)
// ============================================================
// Coils 5 and 6 move the transfer switch; 1 (stop) and 3 (auto, which ends a
// manually started run) take the set off load when it is on load. Give the
// load controller the chance to pause the chargers first, so the switch moves
// unloaded. The command is held for at most SHED_WAIT_MS and then sent
// whatever happened. On the main loop there is no wait: that is the task that
// would carry out the shed.
void SmartgenHSC941::wait_for_load_shed_(uint16_t coil_address) {
  LoadController *load = this->load_controller_;
  if (load == nullptr)
    return;
  const bool moves_switch = coil_address == 5 || coil_address == 6;
  const bool ends_run = coil_address == 1 || coil_address == 3;
  if (!moves_switch && !(ends_run && this->is_gen_on_load()))
    return;
  load->request_shed();
  if (xTaskGetCurrentTaskHandle() == this->main_task_)
    return;
  const uint32_t start = now_ms();
  // The chargers were just given their time and did not answer: the commands
  // that follow in the same action (stop, then auto) are not held as well.
  if (this->shed_timed_out_ && (start - this->shed_timed_out_ms_) < SHED_BURST_MS)
    return;
  this->shed_timed_out_ = false;
  while (!load->is_shed() && (now_ms() - start) < SHED_WAIT_MS)
    vTaskDelay(pdMS_TO_TICKS(50));
  if (!load->is_shed()) {
    this->shed_timed_out_ms_ = now_ms();
    this->shed_timed_out_ = true;
  }
  if (!load->is_shed())
    ESP_LOGW(TAG, "Coil %u: the load was not shed within %u ms, sending anyway", coil_address, (unsigned) SHED_WAIT_MS);
}

bool SmartgenHSC941::write_coil(uint16_t coil_address, bool value) {
  this->wait_for_load_shed_(coil_address);

  uint8_t request[6];
  request[0] = this->address_;
  request[1] = FC_WRITE_SINGLE_COIL;
  request[2] = (coil_address >> 8) & 0xFF;
  request[3] = coil_address & 0xFF;
  // Modbus FC05 output value: 0xFF00 = ON, 0x0000 = OFF
  request[4] = value ? 0xFF : 0x00;
  request[5] = 0x00;

  ESP_LOGD(TAG, "Write coil %u = %s (request: %02X %02X %02X %02X %02X %02X)",
           coil_address, value ? "ON" : "OFF",
           request[0], request[1], request[2], request[3], request[4], request[5]);

  // A successful response echoes the request
  uint8_t response[6];
  size_t resp_len = 0;

  bool ok = this->send_and_receive_(request, sizeof(request), response, &resp_len, sizeof(response));
  if (ok && memcmp(request, response, sizeof(request)) != 0) {
    ESP_LOGW(TAG, "Coil %u write: response does not echo the request", coil_address);
    ok = false;
  }

  if (ok) {
    ESP_LOGI(TAG, "Coil %u write successful", coil_address);
  } else {
    ESP_LOGW(TAG, "Coil %u write failed", coil_address);
  }

  // Report the outcome to the main loop (CoilWriteCmd.value carries "ok")
  if (this->coil_result_queue_ != nullptr) {
    CoilWriteCmd result{coil_address, ok};
    xQueueSend(this->coil_result_queue_, &result, 0);
  }

  return ok;
}

// ============================================================
//  Read Config Parameter Block (registers 0x0042-0x00E9)
// ============================================================
bool SmartgenHSC941::read_config_block(uint16_t *data) {
  // 168 registers total, split into two reads of 84 each
  static const uint16_t CFG_START = 0x0042;
  static const uint16_t HALF = 84;

  if (!this->read_holding_registers_(CFG_START, HALF, data)) {
    ESP_LOGW(TAG, "Config read failed (block 1: 0x%04X-0x%04X)", CFG_START, CFG_START + HALF - 1);
    return false;
  }

  vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));

  if (!this->read_holding_registers_(CFG_START + HALF, HALF, data + HALF)) {
    ESP_LOGW(TAG, "Config read failed (block 2: 0x%04X-0x%04X)",
             CFG_START + HALF, CFG_START + 2 * HALF - 1);
    return false;
  }

  return true;
}

// ============================================================
//  Settings (parameter table) — read at 0x004B-0x00E9, written at 1000-1158
// ============================================================
// Only settings whose register is identified are writable: by the manual's
// Table 10, SmartGen's PC software, and the values a live controller holds.
// Limits are raw register values from Table 10; settings the manual shows
// with one decimal are stored x10. `dangerous` marks the ones that can stop
// the set from running or protecting itself when wrong (speed governing,
// crank disconnect, output and sensor assignment); callers must ask for those
// explicitly. Left out on purpose: controller address (0x9F), password
// (0x94), and registers not yet identified (0x4F, 0x83-0x84, 0x8B-0x93,
// 0xA0-0xAF, 0xB3-0xB7, 0xBC-0xCB), and the oil pressure curve 0xDC-0xE9,
// whose points 7 and 8 lie outside this table.
// Custom temperature curve, 0xCC-0xDB: eight resistances in 0.1 ohm (the
// manual allows 0 to 1 kilohm) and eight temperatures. The resistances must
// rise from point 1 to point 8; write_config_register() checks that.
static const SmartgenHSC941::ConfigRange CONFIG_RANGES[] = {
    {0x4B, 0, 16, "Aux Input 4 Function", false},
    {0x4C, 0, 200, "Aux Input 4 Delay", false},
    {0x4D, 0, 15, "Aux Input 5 Function", false},
    {0x4E, 0, 200, "Aux Input 5 Delay", false},
    {0x50, 0, 300, "Choke Time", false},
    {0x51, 0, 3600, "Start Delay", false},
    {0x52, 0, 3600, "Stop Delay", false},
    {0x53, 1, 10, "Start Attempts", false},
    {0x54, 0, 300, "Pre-heating Time", false},
    {0x55, 3, 60, "Cranking Time", false},
    {0x56, 3, 60, "Crank Rest Time", false},
    {0x57, 1, 60, "Safety On Delay", false},
    {0x58, 0, 3600, "Start Idle Time", false},
    {0x59, 0, 3600, "Warming Up Time", false},
    {0x5A, 3, 3600, "Cooling Time", false},
    {0x5B, 0, 3600, "Stop Idle Time", false},
    {0x5C, 0, 120, "ETS Solenoid Hold", false},
    {0x5D, 0, 120, "After Stop Time", false},
    {0x5E, 0, 100, "Switch On Delay", false},
    {0x5F, 1, 300, "Flywheel Teeth", false},
    {0x60, 2, 32, "Generator Poles", false},
    {0x61, 0, 200, "Gen Abnormal Delay", false},
    {0x62, 30, 620, "Gen Over Voltage", false},
    {0x63, 30, 620, "Gen Under Voltage", false},
    {0x64, 0, 6000, "Under Speed", false},
    {0x65, 0, 6000, "Over Speed", false},
    {0x66, 0, 750, "Under Frequency", false},
    {0x67, 0, 750, "Over Frequency", false},
    {0x68, 0, 300, "High Water Temp Shutdown", false},
    {0x69, 0, 1000, "Low Oil Pressure Shutdown", false},
    {0x6A, 0, 1000, "Aux Sensor Shutdown", false},
    {0x6B, 0, 200, "Speed Signal Delay", false},
    {0x6C, 0, 6000, "Rated Speed", true},
    {0x6D, 0, 1, "Aux Input 1 Active", false},
    {0x6E, 0, 1, "Aux Input 2 Active", false},
    {0x6F, 0, 1, "Aux Input 3 Active", false},
    {0x70, 0, 1, "Aux Input 4 Active", false},
    {0x71, 0, 1, "Aux Input 5 Active", false},
    {0x72, 0, 300, "Charging Failure Voltage", false},
    {0x73, 120, 400, "Battery Over Voltage", false},
    {0x74, 40, 300, "Battery Under Voltage", false},
    {0x75, 0, 90, "Starting Angle", true},
    {0x76, 0, 90, "Crank Disconnect Angle", true},
    {0x77, 1, 3000, "P Gain", true},
    {0x78, 1, 3000, "I Gain", true},
    {0x79, 1, 3000, "D Gain", true},
    {0x7A, 1, 1000, "Overall Gain", true},
    {0x7B, 1, 1000, "Gain Window", true},
    {0x7C, 1000, 3000, "Window Gain", true},
    {0x7D, 0, 1000, "Position Gain", true},
    {0x7E, 0, 100, "Compensation Gain", true},
    {0x7F, 0, 17, "Aux Output 1 Function", true},
    {0x80, 0, 17, "Aux Output 2 Function", true},
    {0x81, 0, 17, "Aux Output 3 Function", true},
    {0x82, 0, 17, "Aux Output 4 Function", true},
    {0x85, 0, 16, "Aux Input 1 Function", false},
    {0x86, 0, 200, "Aux Input 1 Delay", false},
    {0x87, 0, 16, "Aux Input 2 Function", false},
    {0x88, 0, 200, "Aux Input 2 Delay", false},
    {0x89, 0, 16, "Aux Input 3 Function", false},
    {0x8A, 0, 200, "Aux Input 3 Delay", false},
    {0x95, 0, 3, "Crank Disconnect Condition", true},
    {0x96, 0, 3000, "Crank Disconnect Speed", true},
    {0x97, 0, 300, "Crank Disconnect Frequency", true},
    {0x98, 0, 400, "Crank Disconnect Oil Pressure", true},
    {0x99, 0, 1, "High Temp Inhibit Shutdown", true},
    {0x9A, 0, 1, "Low Oil Pressure Inhibit Shutdown", true},
    {0x9B, 0, 3, "Voltage Input Mode", true},
    {0x9C, 0, 6000, "Idling Speed", true},
    {0x9D, 0, 6000, "Idle Slope", true},
    {0x9E, 1, 1000, "Idle Gain", true},
    {0xB0, 0, 12, "Water Temp Sensor Type", true},
    {0xB1, 0, 12, "Oil Pressure Sensor Type", true},
    {0xB2, 0, 3, "Aux Sensor Reuse", true},
    {0xB8, 0, 300, "High Water Temp Warning", false},
    {0xB9, 0, 1000, "Low Oil Pressure Warning", false},
    {0xBA, 0, 1000, "Aux Sensor Warning", false},
    {0xBB, 0, 16, "Aux Input 6 Function", false},
    {0xCC, 0, 10000, "Temp Curve Resistance 1", true},
    {0xCD, 0, 10000, "Temp Curve Resistance 2", true},
    {0xCE, 0, 10000, "Temp Curve Resistance 3", true},
    {0xCF, 0, 10000, "Temp Curve Resistance 4", true},
    {0xD0, 0, 10000, "Temp Curve Resistance 5", true},
    {0xD1, 0, 10000, "Temp Curve Resistance 6", true},
    {0xD2, 0, 10000, "Temp Curve Resistance 7", true},
    {0xD3, 0, 10000, "Temp Curve Resistance 8", true},
    {0xD4, 0, 300, "Temp Curve Temperature 1", true},
    {0xD5, 0, 300, "Temp Curve Temperature 2", true},
    {0xD6, 0, 300, "Temp Curve Temperature 3", true},
    {0xD7, 0, 300, "Temp Curve Temperature 4", true},
    {0xD8, 0, 300, "Temp Curve Temperature 5", true},
    {0xD9, 0, 300, "Temp Curve Temperature 6", true},
    {0xDA, 0, 300, "Temp Curve Temperature 7", true},
    {0xDB, 0, 300, "Temp Curve Temperature 8", true},
};

const SmartgenHSC941::ConfigRange *SmartgenHSC941::config_ranges(size_t *count) {
  *count = sizeof(CONFIG_RANGES) / sizeof(CONFIG_RANGES[0]);
  return CONFIG_RANGES;
}

const char *SmartgenHSC941::config_write_result_text(ConfigWriteResult result) {
  switch (result) {
    case CFG_WRITE_OK:
      return "";
    case CFG_WRITE_NOT_WRITABLE:
      return "This setting cannot be changed from here";
    case CFG_WRITE_OUT_OF_RANGE:
      return "Value is outside the allowed range";
    case CFG_WRITE_CURVE_ORDER:
      return "Curve resistances must rise from point 1 to point 8";
    case CFG_WRITE_NO_LINK:
      return "Controller did not answer";
    case CFG_WRITE_NOT_STOPPED:
      return "Stop the generator before changing settings";
    case CFG_WRITE_NOT_APPLIED:
      return "Controller did not take the new value";
    case CFG_WRITE_UNVERIFIED:
      return "Sent, but the value could not be read back";
  }
  return "";
}

SmartgenHSC941::ConfigWriteResult SmartgenHSC941::write_config_register(uint16_t address, uint16_t value,
                                                                        ConfigWriteInfo *info, bool allow_dangerous) {
  static const uint16_t CFG_TABLE_START = 0x004B;   // where the table is read
  static const uint16_t CFG_WRITE_BASE = 1000;      // where the same table is written
  static const uint16_t ENGINE_STATE_REG = 0x0022;  // 0 = Standby (protocol Table 14)
  static const uint16_t CURVE_R_FIRST = 0x00CC, CURVE_R_LAST = 0x00D3;  // custom temperature curve, resistances
  // Over RS485 the controller applied a write but sent no echo within a second
  // (seen through a gateway, 2026-12-08), so the echo gets a long wait and the
  // read-back, not the echo, decides the outcome.
  static const uint32_t ECHO_TIMEOUT_MS = 3000;
  static const int READ_BACK_TRIES = 3;
  static const uint32_t READ_BACK_GAP_MS = 300;

  ConfigWriteInfo local;
  if (info == nullptr)
    info = &local;
  *info = ConfigWriteInfo{};

  const ConfigRange *range = nullptr;
  for (const auto &r : CONFIG_RANGES) {
    if (r.address == address) {
      range = &r;
      break;
    }
  }
  if (range == nullptr || (range->dangerous && !allow_dangerous))
    return CFG_WRITE_NOT_WRITABLE;
  if (value < range->min || value > range->max)
    return CFG_WRITE_OUT_OF_RANGE;

  // The manual says to change settings only in standby, or the set may alarm
  // or shut down. Ask the controller itself rather than trust the last poll.
  uint16_t state = 0xFFFF;
  if (!this->read_holding_registers_(ENGINE_STATE_REG, 1, &state))
    return CFG_WRITE_NO_LINK;
  if (state != 0) {
    ESP_LOGW(TAG, "%s not written: engine state is %s", range->name, engine_state_text(state));
    return CFG_WRITE_NOT_STOPPED;
  }

  const uint16_t write_reg = CFG_WRITE_BASE + (address - CFG_TABLE_START);

  // A curve whose resistances do not rise is an error to the controller (user
  // manual, section 10), so each point must stay between its neighbours.
  if (address >= CURVE_R_FIRST && address <= CURVE_R_LAST) {
    uint16_t r[CURVE_R_LAST - CURVE_R_FIRST + 1];
    vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));
    if (!this->read_holding_registers_(CFG_WRITE_BASE + (CURVE_R_FIRST - CFG_TABLE_START), sizeof(r) / sizeof(r[0]), r))
      return CFG_WRITE_NO_LINK;
    const int i = address - CURVE_R_FIRST;
    if ((i > 0 && value < r[i - 1]) || (address < CURVE_R_LAST && value > r[i + 1])) {
      ESP_LOGW(TAG, "%s not written: %u is not between its neighbours", range->name, value);
      return CFG_WRITE_CURVE_ORDER;
    }
  }

  vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));
  if (!this->read_holding_registers_(write_reg, 1, &info->old_value))
    return CFG_WRITE_NO_LINK;
  info->read_back = info->old_value;
  if (info->old_value == value)
    return CFG_WRITE_OK;  // nothing to change

  uint8_t request[6];
  request[0] = this->address_;
  request[1] = FC_WRITE_SINGLE_REGISTER;
  request[2] = (write_reg >> 8) & 0xFF;
  request[3] = write_reg & 0xFF;
  request[4] = (value >> 8) & 0xFF;
  request[5] = value & 0xFF;
  uint8_t response[6];
  size_t resp_len = 0;
  vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));
  info->echoed = this->send_and_receive_(request, sizeof(request), response, &resp_len, sizeof(response),
                                         ECHO_TIMEOUT_MS) &&
                 memcmp(request, response, sizeof(request)) == 0;
  if (!info->echoed && this->txn_error_ == LINK_EXCEPTION) {
    // The controller itself refused: nothing was written.
    ESP_LOGW(TAG, "Setting 0x%04X (register %u): controller rejected the write", address, write_reg);
    return CFG_WRITE_NOT_APPLIED;
  }

  bool read_ok = false;
  for (int i = 0; i < READ_BACK_TRIES && !read_ok; i++) {
    vTaskDelay(pdMS_TO_TICKS(i == 0 ? INTER_FRAME_DELAY_MS : READ_BACK_GAP_MS));
    read_ok = this->read_holding_registers_(write_reg, 1, &info->read_back);
  }
  if (!read_ok) {
    ESP_LOGW(TAG, "Setting 0x%04X (register %u) = %u sent, but it could not be read back", address, write_reg, value);
    return CFG_WRITE_UNVERIFIED;
  }
  if (info->read_back != value) {
    ESP_LOGW(TAG, "Setting 0x%04X (register %u): wrote %u, controller still has %u", address, write_reg, value,
             info->read_back);
    return CFG_WRITE_NOT_APPLIED;
  }
  ESP_LOGI(TAG, "%s (register %u): %u -> %u%s", range->name, write_reg, info->old_value, value,
           info->echoed ? "" : " (no echo, confirmed by read-back)");
  return CFG_WRITE_OK;
}

// ============================================================
//  Publish Coil Bit to Binary Sensor
// ============================================================
void SmartgenHSC941::publish_coil_bit_(binary_sensor::BinarySensor *bs,
                                        const uint8_t *data,
                                        uint16_t bit_offset) {
  if (bs == nullptr)
    return;
  uint16_t byte_idx = bit_offset / 8;
  uint8_t bit_idx = bit_offset % 8;
  bool value = (data[byte_idx] >> bit_idx) & 0x01;
  bs->publish_state(value);
}

// ============================================================
//  Process Coil Data (Function Code 01H results)
// ============================================================
void SmartgenHSC941::process_coil_data_(const uint8_t *data, size_t data_len,
                                         uint16_t start_address, uint16_t quantity) {
  // Map coil addresses to binary sensors
  // Each bit in data corresponds to a coil, starting from start_address
  // Bit 0 of byte 0 = start_address, bit 1 = start_address+1, etc.

  struct CoilMapping {
    uint16_t address;
    binary_sensor::BinarySensor *sensor;
  };

  CoilMapping mappings[] = {
    {0, this->common_alarm_bs_},
    {1, this->common_warning_bs_},
    {2, this->common_shutdown_bs_},
    {7, this->gen_on_load_bs_},
    {8, this->emergency_stop_bs_},
    {9, this->overspeed_shutdown_bs_},
    {10, this->underspeed_shutdown_bs_},
    {11, this->loss_speed_signal_shutdown_bs_},
    {12, this->gen_overfrequency_shutdown_bs_},
    {13, this->gen_underfrequency_shutdown_bs_},
    {14, this->gen_overvoltage_shutdown_bs_},
    {15, this->gen_undervoltage_shutdown_bs_},
    {16, this->gen_overcurrent_shutdown_bs_},
    {17, this->crank_failure_shutdown_bs_},
    {18, this->high_temp_shutdown_in_bs_},
    {19, this->low_op_shutdown_in_bs_},
    {20, this->no_gen_shutdown_bs_},
    {21, this->external_shutdown_input_bs_},
    {22, this->low_fuel_level_shutdown_in_bs_},
    {23, this->low_coolant_level_shutdown_in_bs_},
    {24, this->high_temp_warning_in_bs_},
    {25, this->low_op_warning_in_bs_},
    {27, this->stop_failure_warning_bs_},
    {28, this->low_fuel_level_warning_in_bs_},
    {29, this->charging_failure_warning_bs_},
    {30, this->battery_undervoltage_warning_bs_},
    {31, this->battery_overvoltage_warning_bs_},
    {32, this->external_warning_input_bs_},
    {33, this->loss_speed_signal_warning_bs_},
    {34, this->low_coolant_level_warning_in_bs_},
    {35, this->temp_sensor_open_warning_bs_},
    {36, this->op_sensor_open_warning_bs_},
    {37, this->aux_sensor_open_warning_bs_},
    {38, this->aux_sensor_warning_bs_},
    {40, this->aux_sensor_shutdown_bs_},
    {41, this->in_auto_mode_bs_},
    {42, this->in_manual_mode_bs_},
    {43, this->in_stop_mode_bs_},
    {44, this->temp_sensor_open_shutdown_bs_},
    {45, this->op_sensor_open_shutdown_bs_},
    {46, this->low_engine_oil_level_shutdown_in_bs_},
    {47, this->aux_sensor_open_shutdown_bs_},
    {48, this->emergency_stop_input_bs_},
    {49, this->aux_input_1_bs_},
    {50, this->aux_input_2_bs_},
    {51, this->aux_input_3_bs_},
    {52, this->aux_input_4_bs_},
    {53, this->aux_input_5_bs_},
    {54, this->aux_input_6_bs_},
    {56, this->start_relay_output_bs_},
    {57, this->fuel_relay_output_bs_},
    {58, this->aux_output_1_bs_},
    {59, this->aux_output_2_bs_},
    {60, this->aux_output_3_bs_},
    {61, this->aux_output_4_bs_},
    {64, this->high_temp_shutdown_bs_},
    {65, this->low_op_shutdown_bs_},
    {80, this->high_temp_warning_bs_},
    {81, this->low_op_warning_bs_},
  };

  for (auto &m : mappings) {
    if (m.sensor == nullptr)
      continue;
    // Check if this coil address is within our read range
    if (m.address >= start_address && m.address < start_address + quantity) {
      uint16_t bit_offset = m.address - start_address;
      this->publish_coil_bit_(m.sensor, data, bit_offset);
    }
  }
}

// ============================================================
//  Process Register Data (Function Code 03H results)
// ============================================================
void SmartgenHSC941::process_register_data_(const uint16_t *data,
                                             uint16_t start_address,
                                             uint16_t quantity) {
  // Helper lambda: get register value with bounds check
  auto get_reg = [&](uint16_t addr) -> int32_t {
    if (addr < start_address || addr >= start_address + quantity)
      return -1;  // Out of range sentinel
    return data[addr - start_address];
  };

  // Helper: get register as signed 16-bit
  auto get_reg_signed = [&](uint16_t addr) -> int32_t {
    if (addr < start_address || addr >= start_address + quantity)
      return -999999;
    int16_t val = (int16_t) data[addr - start_address];
    return val;
  };

  // Helper: publish if sensor exists and value is valid
  auto pub = [](sensor::Sensor *s, float value) {
    if (s != nullptr)
      s->publish_state(value);
  };

  // SmartGen uses several sentinel values for "no data / sensor not connected":
  //   0x7FFE (32766), 0x7FFF (32767), 0xFFFF (65535)
  auto pub_if_valid = [&pub](sensor::Sensor *s, uint16_t raw, float ratio) {
    if (s == nullptr)
      return;
    if (raw == 0x7FFE || raw == 0x7FFF || raw == 0xFFFF) {
      s->publish_state(NAN);  // No valid data / sensor not connected
      return;
    }
    pub(s, (float) raw * ratio);
  };

  auto pub_signed = [&pub](sensor::Sensor *s, int16_t raw, float ratio) {
    if (s == nullptr)
      return;
    // 0x7FFE (32766), 0x7FFF (32767), 0x8000 (-32768) = sentinels
    if (raw == 32766 || raw == 32767 || raw == -32768) {
      s->publish_state(NAN);
      return;
    }
    pub(s, (float) raw * ratio);
  };

  int32_t v;

  // Register 0007: Gen. UA (ratio 1, V)
  v = get_reg(0x0007);
  if (v >= 0) pub_if_valid(this->gen_voltage_a_sensor_, (uint16_t) v, 1.0f);

  // Register 0008: Gen. UB
  v = get_reg(0x0008);
  if (v >= 0) pub_if_valid(this->gen_voltage_b_sensor_, (uint16_t) v, 1.0f);

  // Register 0009: Gen. UC
  v = get_reg(0x0009);
  if (v >= 0) pub_if_valid(this->gen_voltage_c_sensor_, (uint16_t) v, 1.0f);

  // Register 0010: Gen. UAB
  v = get_reg(0x000A);
  if (v >= 0) pub_if_valid(this->gen_voltage_ab_sensor_, (uint16_t) v, 1.0f);

  // Register 0011: Gen. UBC
  v = get_reg(0x000B);
  if (v >= 0) pub_if_valid(this->gen_voltage_bc_sensor_, (uint16_t) v, 1.0f);

  // Register 0012: Gen. UCA
  v = get_reg(0x000C);
  if (v >= 0) pub_if_valid(this->gen_voltage_ca_sensor_, (uint16_t) v, 1.0f);

  // Register 0013: Gen. Frequency. The protocol document says 0.01 Hz, but a
  // running set (software 17) sent 599 at 1783 r/min, so it is 0.1 Hz.
  v = get_reg(0x000D);
  if (v >= 0) pub_if_valid(this->gen_frequency_sensor_, (uint16_t) v, 0.1f);

  // Register 0014: Phase A Current (ratio 0.1 A)
  v = get_reg(0x000E);
  if (v >= 0) pub_if_valid(this->phase_a_current_sensor_, (uint16_t) v, 0.1f);

  // Register 0015: Phase B Current
  v = get_reg(0x000F);
  if (v >= 0) pub_if_valid(this->phase_b_current_sensor_, (uint16_t) v, 0.1f);

  // Register 0016: Phase C Current
  v = get_reg(0x0010);
  if (v >= 0) pub_if_valid(this->phase_c_current_sensor_, (uint16_t) v, 0.1f);

  // Register 0017: Water Temp (ratio 1, °C)
  v = get_reg(0x0011);
  if (v >= 0) pub_if_valid(this->water_temp_sensor_, (uint16_t) v, 1.0f);

  // Register 0018: Water Temp Resistance (ratio 0.1, Ω)
  v = get_reg(0x0012);
  if (v >= 0) pub_if_valid(this->water_temp_resistance_sensor_, (uint16_t) v, 0.1f);

  // Register 0019: Oil Pressure (ratio 1, kPa)
  v = get_reg(0x0013);
  if (v >= 0) pub_if_valid(this->oil_pressure_sensor_, (uint16_t) v, 1.0f);

  // Register 0020: OP Resistance (ratio 0.1, Ω)
  v = get_reg(0x0014);
  if (v >= 0) pub_if_valid(this->oil_pressure_resistance_sensor_, (uint16_t) v, 0.1f);

  // Register 0021: Aux Sensor 1 (ratio 1)
  v = get_reg(0x0015);
  if (v >= 0) pub_if_valid(this->aux_sensor_1_sensor_, (uint16_t) v, 1.0f);

  // Register 0022: Aux Sensor 1 Resistance (ratio 0.1, Ω)
  v = get_reg(0x0016);
  if (v >= 0) pub_if_valid(this->aux_sensor_1_resistance_sensor_, (uint16_t) v, 0.1f);

  // Register 0023: Speed (ratio 1, r/min)
  v = get_reg(0x0017);
  if (v >= 0) pub_if_valid(this->engine_speed_sensor_, (uint16_t) v, 1.0f);

  // Register 0024: Battery Voltage (ratio 0.1, V)
  v = get_reg(0x0018);
  if (v >= 0) pub_if_valid(this->battery_voltage_sensor_, (uint16_t) v, 0.1f);

  // Register 0025: D+ Voltage (ratio 0.1, V)
  v = get_reg(0x0019);
  if (v >= 0) pub_if_valid(this->charge_voltage_sensor_, (uint16_t) v, 0.1f);

  // Register 0026: Controller Year
  v = get_reg(0x001A);
  if (v >= 0) pub(this->controller_year_sensor_, (float) (uint16_t) v);

  // Register 0027: Controller Month
  v = get_reg(0x001B);
  if (v >= 0) pub(this->controller_month_sensor_, (float) (uint16_t) v);

  // Register 0028: Controller Day
  v = get_reg(0x001C);
  if (v >= 0) pub(this->controller_day_sensor_, (float) (uint16_t) v);

  // Register 0029: Controller Weekday
  v = get_reg(0x001D);
  if (v >= 0) pub(this->controller_weekday_sensor_, (float) (uint16_t) v);

  // Register 0030: Controller Hour
  v = get_reg(0x001E);
  if (v >= 0) pub(this->controller_hour_sensor_, (float) (uint16_t) v);

  // Register 0031: Controller Minute
  v = get_reg(0x001F);
  if (v >= 0) pub(this->controller_minute_sensor_, (float) (uint16_t) v);

  // Register 0032: Controller Second
  v = get_reg(0x0020);
  if (v >= 0) pub(this->controller_second_sensor_, (float) (uint16_t) v);

  // Register 0034: Engine Running Status
  v = get_reg(0x0022);
  if (v >= 0) pub(this->engine_running_status_sensor_, (float) (uint16_t) v);
  if (v >= 0) this->engine_state_ = v;

  // Register 0035: Delay
  v = get_reg(0x0023);
  if (v >= 0) pub(this->engine_delay_sensor_, (float) (uint16_t) v);

  // Register 0036: Auto Running Status
  v = get_reg(0x0024);
  if (v >= 0) pub(this->auto_running_status_sensor_, (float) (uint16_t) v);

  // Register 0037: Auto Delay
  v = get_reg(0x0025);
  if (v >= 0) pub(this->auto_delay_sensor_, (float) (uint16_t) v);

  // Registers 0042-0043: Engine Accumulated Running Time (hours) = MSB*65536 + LSB
  {
    int32_t msb = get_reg(0x002A);
    int32_t lsb = get_reg(0x002B);
    if (msb >= 0 && lsb >= 0) {
      uint32_t total_hours = ((uint32_t)(uint16_t) msb) * 65536 + (uint16_t) lsb;
      pub(this->engine_total_hours_sensor_, (float) total_hours);
    }
  }

  // Register 0044: Running Time Minutes
  v = get_reg(0x002C);
  if (v >= 0) pub(this->engine_total_minutes_sensor_, (float) (uint16_t) v);

  // Register 0045: Running Time Seconds
  v = get_reg(0x002D);
  if (v >= 0) pub(this->engine_total_seconds_sensor_, (float) (uint16_t) v);

  // Registers 0046-0047: Accumulated Start Times = MSB*65536 + LSB
  {
    int32_t msb = get_reg(0x002E);
    int32_t lsb = get_reg(0x002F);
    if (msb >= 0 && lsb >= 0) {
      uint32_t total_starts = ((uint32_t)(uint16_t) msb) * 65536 + (uint16_t) lsb;
      pub(this->total_start_times_sensor_, (float) total_starts);
    }
  }

  // Registers 0048-0049: Accumulated Electric Energy (kWh) = MSB*65536 + LSB
  {
    int32_t msb = get_reg(0x0030);
    int32_t lsb = get_reg(0x0031);
    if (msb >= 0 && lsb >= 0) {
      uint32_t total_energy = ((uint32_t)(uint16_t) msb) * 65536 + (uint16_t) lsb;
      pub(this->total_energy_sensor_, (float) total_energy);
    }
  }

  // Register 0050: Software Version
  v = get_reg(0x0032);
  if (v >= 0) pub(this->software_version_sensor_, (float) (uint16_t) v);

  // Register 0051: Hardware Version
  v = get_reg(0x0033);
  if (v >= 0) pub(this->hardware_version_sensor_, (float) (uint16_t) v);

  // Register 0052: Phase A Angle (signed)
  v = get_reg_signed(0x0034);
  if (v != -999999) pub_signed(this->phase_a_angle_sensor_, (int16_t) v, 1.0f);

  // Register 0053: Phase B Angle (signed)
  v = get_reg_signed(0x0035);
  if (v != -999999) pub_signed(this->phase_b_angle_sensor_, (int16_t) v, 1.0f);

  // Register 0054: Phase C Angle (signed)
  v = get_reg_signed(0x0036);
  if (v != -999999) pub_signed(this->phase_c_angle_sensor_, (int16_t) v, 1.0f);

  // Register 0055: Phase A Active Power (signed, ratio 0.1 kW)
  v = get_reg_signed(0x0037);
  if (v != -999999) pub_signed(this->phase_a_active_power_sensor_, (int16_t) v, 0.1f);

  // Register 0056: Phase B Active Power
  v = get_reg_signed(0x0038);
  if (v != -999999) pub_signed(this->phase_b_active_power_sensor_, (int16_t) v, 0.1f);

  // Register 0057: Phase C Active Power
  v = get_reg_signed(0x0039);
  if (v != -999999) pub_signed(this->phase_c_active_power_sensor_, (int16_t) v, 0.1f);

  // Register 0058: Total Active Power (signed, ratio 0.1 kW)
  v = get_reg_signed(0x003A);
  if (v != -999999) pub_signed(this->total_active_power_sensor_, (int16_t) v, 0.1f);

  // Register 0059: Reactive Power (signed, ratio 0.1 kVAR)
  v = get_reg_signed(0x003B);
  if (v != -999999) pub_signed(this->reactive_power_sensor_, (int16_t) v, 0.1f);

  // Register 0060: Apparent Power (signed, ratio 0.1 kVA)
  v = get_reg_signed(0x003C);
  if (v != -999999) pub_signed(this->apparent_power_sensor_, (int16_t) v, 0.1f);

  // Register 0061: Power Factor (ratio 0.01)
  v = get_reg(0x003D);
  if (v >= 0) pub_if_valid(this->power_factor_sensor_, (uint16_t) v, 0.01f);

  // Register 0062: Output Load Percentage
  v = get_reg(0x003E);
  if (v >= 0) pub_if_valid(this->output_load_percent_sensor_, (uint16_t) v, 1.0f);

  // Register 0063: Release Year
  v = get_reg(0x003F);
  if (v >= 0) pub(this->release_year_sensor_, (float) (uint16_t) v);

  // Register 0064: Release Month
  v = get_reg(0x0040);
  if (v >= 0) pub(this->release_month_sensor_, (float) (uint16_t) v);

  // Register 0065: Release Day
  v = get_reg(0x0041);
  if (v >= 0) pub(this->release_day_sensor_, (float) (uint16_t) v);
}

// ============================================================
//  Background poll task — runs Modbus I/O off the main loop
// ============================================================
void SmartgenHSC941::poll_task_func_(void *arg) {
  auto *self = static_cast<SmartgenHSC941 *>(arg);
  for (;;) {
    // Wait until update() or queue_coil_write() signals us. A notification may
    // mean "time to poll" or "a coil write was queued" — clearing the count
    // (pdTRUE) collapses several notifications into one wake, but that loses no
    // work because on every wake we both drain all queued writes and run a
    // poll. An extra poll right after a command harmlessly refreshes the state
    // the command just changed.
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    self->drain_coil_write_queue_();
    self->do_poll_();
  }
}

// ============================================================
//  Async coil-write queue (drained by poll task, off the main loop)
// ============================================================
void SmartgenHSC941::queue_coil_write(uint16_t coil_address, bool value) {
  // No background task (synchronous fallback) — write inline, same as before.
  if (this->poll_task_ == nullptr || this->coil_write_queue_ == nullptr) {
    this->write_coil(coil_address, value);
    return;
  }

  CoilWriteCmd cmd{coil_address, value};
  if (xQueueSend(this->coil_write_queue_, &cmd, 0) != pdTRUE) {
    ESP_LOGW(TAG, "Coil write queue full — dropping write to coil %u", coil_address);
    return;
  }

  // Wake the poll task so the write goes out promptly rather than waiting for
  // the next scheduled poll.
  xTaskNotifyGive(this->poll_task_);
}

void SmartgenHSC941::drain_coil_write_queue_() {
  if (this->coil_write_queue_ == nullptr)
    return;

  // Perform every queued write from task context. write_coil() already logs
  // each result at INFO (success) / WARN (failure).
  CoilWriteCmd cmd;
  while (xQueueReceive(this->coil_write_queue_, &cmd, 0) == pdTRUE) {
    this->write_coil(cmd.coil_address, cmd.value);
  }
}

void SmartgenHSC941::do_poll_() {
  ESP_LOGD(TAG, "Polling SmartGen HSC941 at address %u...", this->address_);

  PollResult result{};

  // ---- Read Coils (Function Code 01H) ----
  if (this->read_coils_(POLL_COIL_START, POLL_COIL_COUNT, result.coil_data, &result.coil_data_len)) {
    ESP_LOGD(TAG, "Read %zu bytes of coil data", result.coil_data_len);
    result.coils_ok = true;
  } else {
    ESP_LOGW(TAG, "Failed to read coils %u-%u", POLL_COIL_START, POLL_COIL_START + POLL_COIL_COUNT - 1);
    result.error = this->txn_error_;
  }
  vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));

  // ---- Read Holding Registers (Function Code 03H) ----
  if (this->read_holding_registers_(POLL_REG_START, POLL_REG_COUNT, result.reg_data)) {
    ESP_LOGD(TAG, "Read %u holding registers starting at 0x%04X", POLL_REG_COUNT, POLL_REG_START);
    result.regs_ok = true;
  } else {
    ESP_LOGW(TAG, "Failed to read holding registers 0x%04X-0x%04X", POLL_REG_START,
             POLL_REG_START + POLL_REG_COUNT - 1);
    result.error = this->txn_error_;
  }
  // A reply that framed correctly but had the wrong function code or byte
  // count fails above the transport, which leaves no reason behind.
  if (!result.coils_ok && !result.regs_ok && result.error == LINK_OK)
    result.error = LINK_BAD_RESPONSE;

  // Hand the result to the main loop
  if (this->poll_mutex_) xSemaphoreTake(this->poll_mutex_, portMAX_DELAY);
  this->poll_result_ = result;
  this->poll_data_ready_ = true;
  if (this->poll_mutex_) xSemaphoreGive(this->poll_mutex_);

  // Other units on the bus go last, so they can never delay the controller's
  // own readings.
  const int engine_state = result.regs_ok ? (int) result.reg_data[0x0022 - POLL_REG_START] : -1;
  for (auto *companion : this->bus_companions_)
    companion->poll_bus(this, (result.coils_ok || result.regs_ok) ? LINK_OK : result.error, engine_state);
}

// ============================================================
//  Update — triggers background poll (non-blocking)
// ============================================================
void SmartgenHSC941::update() {
  if (this->poll_task_) {
    // Signal the background task to start polling
    xTaskNotifyGive(this->poll_task_);
  } else {
    // No background task — poll synchronously (fallback)
    this->do_poll_();
  }
}

// ============================================================
//  Loop — process results from background poll on main thread
// ============================================================
void SmartgenHSC941::dispatch_coil_write_results_() {
  if (this->coil_result_queue_ == nullptr)
    return;
  CoilWriteCmd result;
  while (xQueueReceive(this->coil_result_queue_, &result, 0) == pdTRUE) {
    for (auto &callback : this->coil_write_callbacks_)
      callback(result.coil_address, result.value);
  }
}

void SmartgenHSC941::loop() {
  this->dispatch_coil_write_results_();

  if (!this->poll_data_ready_)
    return;

  PollResult result;
  if (this->poll_mutex_) xSemaphoreTake(this->poll_mutex_, portMAX_DELAY);
  result = this->poll_result_;
  this->poll_data_ready_ = false;
  if (this->poll_mutex_) xSemaphoreGive(this->poll_mutex_);

  this->process_poll_results_(result);
}

const char *SmartgenHSC941::link_error_text(LinkError error) {
  switch (error) {
    case LINK_OK:
      return "";
    case LINK_NO_NETWORK:
      return "No network";
    case LINK_GATEWAY_UNREACHABLE:
      return "Gateway unreachable";
    case LINK_GATEWAY_SILENT:
      return "Gateway not responding";
    case LINK_NO_RESPONSE:
      return "No reply from controller";
    case LINK_CONTROLLER_SILENT:
      return "Gateway up, controller silent";
    case LINK_EXCEPTION:
      return "Controller rejected request";
    case LINK_BAD_RESPONSE:
      return "Garbled reply";
    case LINK_BUSY:
      return "Bus busy";
  }
  return "";
}

void SmartgenHSC941::process_poll_results_(const PollResult &result) {
  if (result.coils_ok) {
    this->process_coil_data_(result.coil_data, result.coil_data_len, POLL_COIL_START, POLL_COIL_COUNT);
    memcpy(this->coil_snapshot_, result.coil_data, sizeof(this->coil_snapshot_));
    this->coils_valid_ = true;
  }

  if (result.regs_ok) {
    this->process_register_data_(result.reg_data, POLL_REG_START, POLL_REG_COUNT);
  }

  // Track communication health
  if (result.coils_ok || result.regs_ok) {
    this->comm_failures_ = 0;
    this->has_data_ = true;
    this->link_error_ = LINK_OK;
    this->status_clear_warning();
  } else {
    // Saturate: letting the uint8_t wrap would report "connected" again after
    // 256 failed polls.
    if (this->comm_failures_ < MAX_FAILURES)
      this->comm_failures_++;
    this->link_error_ = result.error;
    if (this->comm_failures_ >= MAX_FAILURES && !this->status_has_warning()) {
      this->status_set_warning("Communication failure");
      ESP_LOGE(TAG, "%u consecutive communication failures — reporting disconnected (%s)", this->comm_failures_,
               this->get_link_error_text());
    }
  }
}

// ============================================================
//  JSON Builders for Web UI
// ============================================================

static void json_append_sensor(std::string &out, const char *key, sensor::Sensor *s, bool &first) {
  if (s == nullptr)
    return;
  if (!first) out += ',';
  first = false;
  out += '"';
  out += key;
  out += "\":";
  if (std::isnan(s->state)) {
    out += "null";
  } else {
    char buf[32];
    snprintf(buf, sizeof(buf), "%.2f", s->state);
    out += buf;
  }
}

static void json_append_bs(std::string &out, const char *key, binary_sensor::BinarySensor *s, bool &first) {
  if (s == nullptr)
    return;
  if (!first) out += ',';
  first = false;
  out += '"';
  out += key;
  out += "\":";
  out += s->state ? "true" : "false";
}

// ============================================================
//  Engine running status names — protocol Table 14 (register 0034 / 0x0022)
// ============================================================
const char *SmartgenHSC941::engine_state_text(int state) {
  static const char *const STATES[] = {
      "Standby",     "Preheat", "Fuel Output",  "Crank",   "Crank Rest",
      "Safety On",   "Start Idle", "Warming Up", "Wait On-load", "Running",
      "Cooling",     "Stop Idle", "ETS",        "Wait Stop", "Stop Fail",
  };
  if (state < 0 || state >= (int) (sizeof(STATES) / sizeof(STATES[0])))
    return "Unknown";
  return STATES[state];
}

void SmartgenHSC941::build_sensors_json(std::string &out) {
  out += '{';
  bool first = true;
  json_append_sensor(out, "gen_va", gen_voltage_a_sensor_, first);
  json_append_sensor(out, "gen_vb", gen_voltage_b_sensor_, first);
  json_append_sensor(out, "gen_vc", gen_voltage_c_sensor_, first);
  json_append_sensor(out, "gen_vab", gen_voltage_ab_sensor_, first);
  json_append_sensor(out, "gen_vbc", gen_voltage_bc_sensor_, first);
  json_append_sensor(out, "gen_vca", gen_voltage_ca_sensor_, first);
  json_append_sensor(out, "gen_freq", gen_frequency_sensor_, first);
  json_append_sensor(out, "ia", phase_a_current_sensor_, first);
  json_append_sensor(out, "ib", phase_b_current_sensor_, first);
  json_append_sensor(out, "ic", phase_c_current_sensor_, first);
  json_append_sensor(out, "water_temp", water_temp_sensor_, first);
  json_append_sensor(out, "water_temp_r", water_temp_resistance_sensor_, first);
  json_append_sensor(out, "oil_press", oil_pressure_sensor_, first);
  json_append_sensor(out, "oil_press_r", oil_pressure_resistance_sensor_, first);
  json_append_sensor(out, "aux1", aux_sensor_1_sensor_, first);
  json_append_sensor(out, "aux1_r", aux_sensor_1_resistance_sensor_, first);
  json_append_sensor(out, "rpm", engine_speed_sensor_, first);
  json_append_sensor(out, "batt_v", battery_voltage_sensor_, first);
  json_append_sensor(out, "charge_v", charge_voltage_sensor_, first);
  json_append_sensor(out, "ctrl_year", controller_year_sensor_, first);
  json_append_sensor(out, "ctrl_month", controller_month_sensor_, first);
  json_append_sensor(out, "ctrl_day", controller_day_sensor_, first);
  json_append_sensor(out, "ctrl_wday", controller_weekday_sensor_, first);
  json_append_sensor(out, "ctrl_hour", controller_hour_sensor_, first);
  json_append_sensor(out, "ctrl_min", controller_minute_sensor_, first);
  json_append_sensor(out, "ctrl_sec", controller_second_sensor_, first);
  json_append_sensor(out, "eng_status", engine_running_status_sensor_, first);
  json_append_sensor(out, "eng_delay", engine_delay_sensor_, first);
  json_append_sensor(out, "auto_status", auto_running_status_sensor_, first);
  json_append_sensor(out, "auto_delay", auto_delay_sensor_, first);
  json_append_sensor(out, "total_hours", engine_total_hours_sensor_, first);
  json_append_sensor(out, "total_min", engine_total_minutes_sensor_, first);
  json_append_sensor(out, "total_sec", engine_total_seconds_sensor_, first);
  json_append_sensor(out, "total_starts", total_start_times_sensor_, first);
  json_append_sensor(out, "total_kwh", total_energy_sensor_, first);
  json_append_sensor(out, "sw_ver", software_version_sensor_, first);
  json_append_sensor(out, "hw_ver", hardware_version_sensor_, first);
  json_append_sensor(out, "angle_a", phase_a_angle_sensor_, first);
  json_append_sensor(out, "angle_b", phase_b_angle_sensor_, first);
  json_append_sensor(out, "angle_c", phase_c_angle_sensor_, first);
  json_append_sensor(out, "pa_kw", phase_a_active_power_sensor_, first);
  json_append_sensor(out, "pb_kw", phase_b_active_power_sensor_, first);
  json_append_sensor(out, "pc_kw", phase_c_active_power_sensor_, first);
  json_append_sensor(out, "total_kw", total_active_power_sensor_, first);
  json_append_sensor(out, "kvar", reactive_power_sensor_, first);
  json_append_sensor(out, "kva", apparent_power_sensor_, first);
  json_append_sensor(out, "pf", power_factor_sensor_, first);
  json_append_sensor(out, "load_pct", output_load_percent_sensor_, first);
  json_append_sensor(out, "rel_year", release_year_sensor_, first);
  json_append_sensor(out, "rel_month", release_month_sensor_, first);
  json_append_sensor(out, "rel_day", release_day_sensor_, first);
  out += '}';
}

void SmartgenHSC941::build_binary_sensors_json(std::string &out) {
  out += '{';
  bool first = true;
  json_append_bs(out, "alarm", common_alarm_bs_, first);
  json_append_bs(out, "warning", common_warning_bs_, first);
  json_append_bs(out, "shutdown", common_shutdown_bs_, first);
  json_append_bs(out, "on_load", gen_on_load_bs_, first);
  json_append_bs(out, "estop", emergency_stop_bs_, first);
  json_append_bs(out, "overspeed_sd", overspeed_shutdown_bs_, first);
  json_append_bs(out, "underspeed_sd", underspeed_shutdown_bs_, first);
  json_append_bs(out, "loss_speed_sd", loss_speed_signal_shutdown_bs_, first);
  json_append_bs(out, "overfreq_sd", gen_overfrequency_shutdown_bs_, first);
  json_append_bs(out, "underfreq_sd", gen_underfrequency_shutdown_bs_, first);
  json_append_bs(out, "overvolt_sd", gen_overvoltage_shutdown_bs_, first);
  json_append_bs(out, "undervolt_sd", gen_undervoltage_shutdown_bs_, first);
  json_append_bs(out, "overcurr_sd", gen_overcurrent_shutdown_bs_, first);
  json_append_bs(out, "crank_fail_sd", crank_failure_shutdown_bs_, first);
  json_append_bs(out, "hi_temp_sd_in", high_temp_shutdown_in_bs_, first);
  json_append_bs(out, "lo_op_sd_in", low_op_shutdown_in_bs_, first);
  json_append_bs(out, "no_gen_sd", no_gen_shutdown_bs_, first);
  json_append_bs(out, "ext_sd", external_shutdown_input_bs_, first);
  json_append_bs(out, "lo_fuel_sd_in", low_fuel_level_shutdown_in_bs_, first);
  json_append_bs(out, "lo_cool_sd_in", low_coolant_level_shutdown_in_bs_, first);
  json_append_bs(out, "hi_temp_w_in", high_temp_warning_in_bs_, first);
  json_append_bs(out, "lo_op_w_in", low_op_warning_in_bs_, first);
  json_append_bs(out, "stop_fail_w", stop_failure_warning_bs_, first);
  json_append_bs(out, "lo_fuel_w_in", low_fuel_level_warning_in_bs_, first);
  json_append_bs(out, "charge_fail_w", charging_failure_warning_bs_, first);
  json_append_bs(out, "batt_uv_w", battery_undervoltage_warning_bs_, first);
  json_append_bs(out, "batt_ov_w", battery_overvoltage_warning_bs_, first);
  json_append_bs(out, "ext_w", external_warning_input_bs_, first);
  json_append_bs(out, "loss_speed_w", loss_speed_signal_warning_bs_, first);
  json_append_bs(out, "lo_cool_w_in", low_coolant_level_warning_in_bs_, first);
  json_append_bs(out, "temp_open_w", temp_sensor_open_warning_bs_, first);
  json_append_bs(out, "op_open_w", op_sensor_open_warning_bs_, first);
  json_append_bs(out, "aux_open_w", aux_sensor_open_warning_bs_, first);
  json_append_bs(out, "aux_w", aux_sensor_warning_bs_, first);
  json_append_bs(out, "aux_sd", aux_sensor_shutdown_bs_, first);
  json_append_bs(out, "auto_mode", in_auto_mode_bs_, first);
  json_append_bs(out, "manual_mode", in_manual_mode_bs_, first);
  json_append_bs(out, "stop_mode", in_stop_mode_bs_, first);
  json_append_bs(out, "temp_open_sd", temp_sensor_open_shutdown_bs_, first);
  json_append_bs(out, "op_open_sd", op_sensor_open_shutdown_bs_, first);
  json_append_bs(out, "lo_oil_sd_in", low_engine_oil_level_shutdown_in_bs_, first);
  json_append_bs(out, "aux_open_sd", aux_sensor_open_shutdown_bs_, first);
  json_append_bs(out, "estop_in", emergency_stop_input_bs_, first);
  json_append_bs(out, "aux_in1", aux_input_1_bs_, first);
  json_append_bs(out, "aux_in2", aux_input_2_bs_, first);
  json_append_bs(out, "aux_in3", aux_input_3_bs_, first);
  json_append_bs(out, "aux_in4", aux_input_4_bs_, first);
  json_append_bs(out, "aux_in5", aux_input_5_bs_, first);
  json_append_bs(out, "aux_in6", aux_input_6_bs_, first);
  json_append_bs(out, "start_relay", start_relay_output_bs_, first);
  json_append_bs(out, "fuel_relay", fuel_relay_output_bs_, first);
  json_append_bs(out, "aux_out1", aux_output_1_bs_, first);
  json_append_bs(out, "aux_out2", aux_output_2_bs_, first);
  json_append_bs(out, "aux_out3", aux_output_3_bs_, first);
  json_append_bs(out, "aux_out4", aux_output_4_bs_, first);
  json_append_bs(out, "hi_temp_sd", high_temp_shutdown_bs_, first);
  json_append_bs(out, "lo_op_sd", low_op_shutdown_bs_, first);
  json_append_bs(out, "hi_temp_w", high_temp_warning_bs_, first);
  json_append_bs(out, "lo_op_w", low_op_warning_bs_, first);
  out += '}';
}

void SmartgenHSC941::build_status_json(std::string &out) {
  out += "{\"connected\":";
  out += this->is_connected() ? "true" : "false";
  // "connected" only means "not given up yet"; "online" means the values
  // below are current. UIs must key status displays on "online".
  out += ",\"online\":";
  out += this->is_online() ? "true" : "false";
  out += ",\"link_error\":\"";
  out += this->get_link_error_text();
  out += "\",\"sensors\":";
  this->build_sensors_json(out);
  out += ",\"binary\":";
  this->build_binary_sensors_json(out);
  for (auto *companion : this->bus_companions_)
    companion->append_status_json(out);
  out += '}';
}

}  // namespace smartgen_hsc941
}  // namespace esphome
