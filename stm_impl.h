#ifndef NRF24L01_STM_IMPL_H_
#define NRF24L01_STM_IMPL_H_

/*
  STM HAL glue for nrf24l01_stm.h

  Instructions:
  - Either edit the default defines below to match your board, or define them
    in your project compiler flags / a central header before including this file.
  - Provide real GPIO ports/pins and an SPI handle (e.g. &hspi1).
  - Then register the callbacks with the radio instance:
      radio.setSpiTransfer(nrf24_spi_transfer);
      radio.setPinWrite(nrf24_pin_write);
      radio.setDelay(nrf24_delay);
*/

#include <stdint.h>

/* Include your STM HAL header here (adjust to your MCU series) */
#ifndef NRF24_STM_HAL_HEADER
// Example default -- change if using a different series
#define NRF24_STM_HAL_HEADER "stm32f1xx_hal.h"
#endif
#include NRF24_STM_HAL_HEADER

/* Default hardware mappings (override in your project) */
#ifndef NRF24_SPI_HANDLE
#define NRF24_SPI_HANDLE (&hspi1)    /* override: pointer to SPI_HandleTypeDef */
#endif

#ifndef NRF24_SPI_TIMEOUT_MS
#define NRF24_SPI_TIMEOUT_MS 10u     /* timeout for HAL SPI calls */
#endif

/* Logical pin IDs used by the minimal driver.
   You can change these logical IDs and map them in nrf24_pin_write below,
   or keep the defaults and pass these IDs to the NRF24L01 constructor. */
#ifndef NRF24_LOGICAL_CE_PIN
#define NRF24_LOGICAL_CE_PIN 1
#endif
#ifndef NRF24_LOGICAL_CSN_PIN
#define NRF24_LOGICAL_CSN_PIN 2
#endif

/* Map logical pins to actual GPIO port/pin. Override as needed. */
#ifndef NRF24_CE_GPIO_PORT
#define NRF24_CE_GPIO_PORT GPIOA
#endif
#ifndef NRF24_CE_GPIO_PIN
#define NRF24_CE_GPIO_PIN  GPIO_PIN_0
#endif

#ifndef NRF24_CSN_GPIO_PORT
#define NRF24_CSN_GPIO_PORT GPIOA
#endif
#ifndef NRF24_CSN_GPIO_PIN
#define NRF24_CSN_GPIO_PIN  GPIO_PIN_1
#endif

/* Optional: other pins (IRQ) */
#ifndef NRF24_IRQ_GPIO_PORT
#define NRF24_IRQ_GPIO_PORT GPIOA
#endif
#ifndef NRF24_IRQ_GPIO_PIN
#define NRF24_IRQ_GPIO_PIN  GPIO_PIN_2
#endif

/* Simple SPI single-byte transfer wrapper */
static inline uint8_t nrf24_spi_transfer(uint8_t tx_byte) {
    uint8_t rx = 0xFF;
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(NRF24_SPI_HANDLE, &tx_byte, &rx, 1, NRF24_SPI_TIMEOUT_MS);
    (void)st; /* ignore status here; you may check/handle errors in your project */
    return rx;
}

/* Pin write implementation: maps logical pin IDs to HAL GPIO operations.
   value: 0 -> reset, non-zero -> set */
static inline void nrf24_pin_write(uint8_t pin_id, uint8_t value) {
    GPIO_PinState state = value ? GPIO_PIN_SET : GPIO_PIN_RESET;
    if (pin_id == NRF24_LOGICAL_CE_PIN) {
        HAL_GPIO_WritePin(NRF24_CE_GPIO_PORT, NRF24_CE_GPIO_PIN, state);
    } else if (pin_id == NRF24_LOGICAL_CSN_PIN) {
        HAL_GPIO_WritePin(NRF24_CSN_GPIO_PORT, NRF24_CSN_GPIO_PIN, state);
    } else {
        /* optional: support IRQ pin drive or other pins if needed */
        /* Example (if driving IRQ pin as input not required): */
        /* if (pin_id == SOME_OTHER_LOGICAL) { ... } */
    }
}

/* Millisecond delay wrapper */
static inline void nrf24_delay(uint32_t ms) {
    HAL_Delay(ms);
}

/* Usage note (example):
   In your main or init code:

     // ensure hspi1 and GPIO init are done by CubeMX or by you
     NRF24L01 radio(NRF24_LOGICAL_CE_PIN, NRF24_LOGICAL_CSN_PIN);
     radio.setSpiTransfer(nrf24_spi_transfer);
     radio.setPinWrite(nrf24_pin_write);
     radio.setDelay(nrf24_delay);

     if (!radio.Init()) { // handle error }
*/

#endif /* NRF24L01_STM_IMPL_H_ */
