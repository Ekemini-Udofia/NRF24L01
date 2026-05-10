#ifndef NRF24L01_STM_H_
#define NRF24L01_STM_H_

#include <stdint.h>
#include <string.h>

#include "nrf24l01_headers.h"

// Replace the stub with a compact, callback-driven implementation
class NRF24L01 {
 private:
  uint8_t CE;
  uint8_t CSN;
  uint8_t IRQ;

  // Minimal callbacks (must be provided by platform code)
  // spi_transfer: send 1 byte over SPI and return received byte
  uint8_t (*spi_transfer)(uint8_t byte);
  // pin_write: write 0/1 to given logical pin id (user maps to actual GPIO)
  void (*pin_write)(uint8_t pin, uint8_t value);
  // delay in ms
  void (*delay_ms)(uint32_t ms);

  // internal rx buffer (fixed 32 bytes)
  uint8_t rx_buf[32];

  // helpers
  void csnLow() {
    if (pin_write) pin_write(CSN, 0);
  }
  void csnHigh() {
    if (pin_write) pin_write(CSN, 1);
  }
  void ceLow() {
    if (pin_write) pin_write(CE, 0);
  }
  void ceHigh() {
    if (pin_write) pin_write(CE, 1);
  }
  void delayMs(uint32_t ms) {
    if (delay_ms) delay_ms(ms);
  }

  uint8_t xfer(uint8_t b) {
    if (spi_transfer) return spi_transfer(b);
    return 0xFF;
  }

  void writeRegister(uint8_t reg, const uint8_t* data, uint8_t len) {
    csnLow();
    xfer(NRF24_INSTR::W_REGISTER | (reg & NRF24_INSTR::REGISTER_MASK));
    for (uint8_t i = 0; i < len; ++i) xfer(data[i]);
    csnHigh();
  }

  void readRegister(uint8_t reg, uint8_t* data, uint8_t len) {
    csnLow();
    xfer(NRF24_INSTR::R_REGISTER | (reg & NRF24_INSTR::REGISTER_MASK));
    for (uint8_t i = 0; i < len; ++i) data[i] = xfer(0xFF);
    csnHigh();
  }

  uint8_t getStatus() {
    csnLow();
    uint8_t s = xfer(NRF24_INSTR::NOP);
    csnHigh();
    return s;
  }

  void flushTx() {
    csnLow();
    xfer(NRF24_INSTR::FLUSH_TX);
    csnHigh();
  }

  void flushRx() {
    csnLow();
    xfer(NRF24_INSTR::FLUSH_RX);
    csnHigh();
  }

 public:
  // constructor
  NRF24L01(uint8_t CE_pin, uint8_t CSN_pin) {
    CE = CE_pin;
    CSN = CSN_pin;
    IRQ = 0;
    spi_transfer = 0;
    pin_write = 0;
    delay_ms = 0;
    memset(rx_buf, 0, sizeof(rx_buf));
  }

  // Callbacks must be set by platform code before Init()
  void setSpiTransfer(uint8_t (*fn)(uint8_t)) { spi_transfer = fn; }
  void setPinWrite(void (*fn)(uint8_t, uint8_t)) { pin_write = fn; }
  void setDelay(void (*fn)(uint32_t)) { delay_ms = fn; }

  // Initialize with minimal defaults (5-byte addr, 32B payload, PRX)
  bool Init() {
    if (!spi_transfer || !pin_write || !delay_ms) return false;

    csnHigh();
    ceLow();
    delayMs(5);

    // CONFIG: PWR_UP=1, PRIM_RX=1, CRC enabled (1 byte)
    uint8_t cfg = (1 << 1) | (1 << 0);  // PWR_UP | PRIM_RX
    writeRegister(NRF24_REG::CONFIG, &cfg, 1);
    delayMs(5);

    // EN_AA: enable auto-ack on pipe0
    uint8_t en_aa = 0x01;
    writeRegister(NRF24_REG::EN_AA, &en_aa, 1);
    // EN_RXADDR: enable pipe0
    uint8_t en_rx = 0x01;
    writeRegister(NRF24_REG::EN_RXADDR, &en_rx, 1);
    // SETUP_AW: 5 bytes
    uint8_t aw = 0x03;
    writeRegister(NRF24_REG::SETUP_AW, &aw, 1);
    // SETUP_RETR: ARD=010 (500us), ARC=3
    uint8_t retr = (0x02 << 4) | 0x03;
    writeRegister(NRF24_REG::SETUP_RETR, &retr, 1);
    // RF_CH: 76
    uint8_t ch = 76;
    writeRegister(NRF24_REG::RF_CH, &ch, 1);
    // RF_SETUP: 1Mbps, 0dBm
    uint8_t rf = 0x06;
    writeRegister(NRF24_REG::RF_SETUP, &rf, 1);

    // Addresses (5 bytes) - default example
    uint8_t addr[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
    writeRegister(NRF24_REG::RX_ADDR_P0, addr, 5);
    writeRegister(NRF24_REG::TX_ADDR, addr, 5);

    // Payload size pipe0 = 32
    uint8_t pw = 32;
    writeRegister(NRF24_REG::RX_PW_P0, &pw, 1);

    flushTx();
    flushRx();

    // Set CE high to enter listening (PRX)
    ceHigh();
    delayMs(2);
    return true;
  }

  // Send data (size <=32). Blocking simple implementation.
  bool sendData(char* data, uint8_t size) {
    if (!spi_transfer || !data) return false;
    if (size == 0 || size > 32) return false;

    // Switch to PTX: clear PRIM_RX
    uint8_t cfg;
    readRegister(NRF24_REG::CONFIG, &cfg, 1);
    cfg &= ~(1 << 0);
    writeRegister(NRF24_REG::CONFIG, &cfg, 1);
    delayMs(2);

    // Write payload
    csnLow();
    xfer(NRF24_INSTR::W_TX_PAYLOAD);
    for (uint8_t i = 0; i < size; ++i) xfer((uint8_t)data[i]);
    csnHigh();

    // Pulse CE to transmit (minimum 10us, use 1ms)
    ceHigh();
    delayMs(1);
    ceLow();

    // Poll status for TX_DS or MAX_RT
    for (int i = 0; i < 200; ++i) {
      uint8_t st = getStatus();
      if (st & ((1 << 5) | (1 << 4))) {
        // clear flags TX_DS and MAX_RT by writing 1s to STATUS
        uint8_t clr = (1 << 5) | (1 << 4);
        writeRegister(NRF24_REG::STATUS, &clr, 1);
        break;
      }
      delayMs(1);
    }

    // Restore PRX mode
    cfg |= (1 << 0);
    writeRegister(NRF24_REG::CONFIG, &cfg, 1);
    delayMs(2);
    ceHigh();
    delayMs(1);
    return true;
  }

  // Receive data from pipe0. Returns true and fills buffer/outSize if data is
  // available. buffer must be at least 32 bytes. outSize will contain the
  // payload length (0..32).
  bool recvData(uint8_t* buffer, uint8_t* outSize) {
    if (!spi_transfer || !buffer || !outSize) return false;

    // Check RX_DR
    uint8_t st = getStatus();
    if (!(st & (1 << 6))) return false;  // no data

    // Read payload width (supports dynamic payloads). Protect against invalid
    // widths.
    csnLow();
    xfer(NRF24_INSTR::R_RX_PL_WID);
    uint8_t payload_len = xfer(0xFF);
    csnHigh();

    if (payload_len == 0 || payload_len > 32) {
      // invalid payload width; flush RX and clear RX_DR
      flushRx();
      uint8_t clr_bad = (1 << 6);
      writeRegister(NRF24_REG::STATUS, &clr_bad, 1);
      return false;
    }

    // Read payload_len bytes
    csnLow();
    xfer(NRF24_INSTR::R_RX_PAYLOAD);
    for (uint8_t i = 0; i < payload_len; ++i) buffer[i] = xfer(0xFF);
    csnHigh();

    // Clear RX_DR
    uint8_t clr = (1 << 6);
    writeRegister(NRF24_REG::STATUS, &clr, 1);

    *outSize = payload_len;
    return true;
  }
};

#endif  // NRF24L01_STM_H_