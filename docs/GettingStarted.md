NRF24L01 driver — Getting Started
=================================

Overview
--------
This driver is a compact, header-only class (nrf24l01_stm.h). It requires three platform callbacks to be provided by your board code before calling Init():
- spi_transfer(uint8_t): transfer one byte over SPI and return the received byte
- pin_write(pin_id, value): drive CE/CSN logical pin IDs to 0 or 1 (map IDs to actual GPIOs in your code)
- delay_ms(ms): millisecond delay

Basic usage (steps)
-------------------
1. Implement the three callbacks in your board code and map logical pin IDs to actual GPIOs.
2. Create an NRF24L01 instance with logical CE and CSN IDs.
3. Register callbacks with setSpiTransfer, setPinWrite and setDelay.
4. Call Init() once to configure the radio (defaults: RX pipe0, 5-byte address, 32B payload).
5. Use sendData(...) to transmit (blocking simple implementation).
6. Use recvData(buffer, &outSize) to receive; provide a buffer >= 32 bytes.

Public API (brief)
------------------
- NRF24L01(uint8_t CE_pin, uint8_t CSN_pin)
  - Construct instance. CE_pin and CSN_pin are logical IDs you will interpret in pin_write.

- void setSpiTransfer(uint8_t (*fn)(uint8_t))
  - Set SPI transfer callback. Called for every transferred byte.

- void setPinWrite(void (*fn)(uint8_t, uint8_t))
  - Set GPIO write callback. Called with (pin_id, 0|1).

- void setDelay(void (*fn)(uint32_t))
  - Set millisecond delay callback.

- bool Init()
  - Initialize the module with minimal, safe defaults (PRX, 5-byte addresses, 32B payload on pipe0).
  - Returns false if callbacks are not set.

- bool sendData(char* data, uint8_t size)
  - Blocking transmit (size must be 1..32). Returns true on basic success (clears TX flags).
  - Caller provides the payload bytes (char*).

- bool recvData(uint8_t* buffer, uint8_t* outSize)
  - If data is available, fills buffer (<=32 bytes) and sets outSize to payload length. Returns true on success.
  - Returns false if no data or on error.

Minimal STM32 HAL glue example
------------------------------
Adapt the following snippets to your project. Replace HAL handles, ports and pins to match your board.

Example callback implementations (STM32 HAL):
```c
#include "stm32f1xx_hal.h" // adjust to your MCU series
extern SPI_HandleTypeDef hspi1;

// Logical pin IDs (choose small integers)
#define PIN_CE  1
#define PIN_CSN 2

// Map logical IDs to real GPIOs
void pin_write_impl(uint8_t pin, uint8_t value) {
    if (pin == PIN_CE) {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, value ? GPIO_PIN_SET : GPIO_PIN_RESET); // example
    } else if (pin == PIN_CSN) {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, value ? GPIO_PIN_SET : GPIO_PIN_RESET); // example
    }
}

// SPI transfer of single byte (full-duplex)
uint8_t spi_transfer_impl(uint8_t tx) {
    uint8_t rx = 0xFF;
    HAL_SPI_TransmitReceive(&hspi1, &tx, &rx, 1, 10); // timeout adjust
    return rx;
}

// Delay implementation
void delay_impl(uint32_t ms) {
    HAL_Delay(ms);
}
```

Usage example in main:
```c
#include "nrf24l01_stm.h"

void example_main(void) {
    NRF24L01 radio(PIN_CE, PIN_CSN);
    radio.setSpiTransfer(spi_transfer_impl);
    radio.setPinWrite(pin_write_impl);
    radio.setDelay(delay_impl);

    if (!radio.Init()) {
        // handle init failure (callbacks not set or hardware error)
    }

    // Transmit example
    char msg[] = "hello";
    radio.sendData(msg, (uint8_t)strlen(msg));

    // Receive loop example
    uint8_t buf[32];
    uint8_t len;
    if (radio.recvData(buf, &len)) {
        // process buf[0..len-1]
    }
}
```

Notes and tips
--------------
- The driver uses logical pin IDs so you can keep a tiny driver and map IDs in pin_write_impl to actual GPIO ports/pins.
- Default payload size is 32 bytes on RX pipe0. sendData accepts payloads up to 32 bytes.
- recvData reads payload width via R_RX_PL_WID and supports dynamic payloads if enabled on the module. It protects against invalid widths and flushes RX if needed.
- Make sure MOSI/MISO/SCLK are connected and SPI is configured in full-duplex master mode at a supported rate.
- For production use you may want to add retries, IRQ-driven receive, and error handling (this driver is minimal and blocking for simplicity).