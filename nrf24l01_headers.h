#ifndef NRF24L01_HEADERS_H_
#define NRF24L01_HEADERS_H_

#include <cstdint>

namespace NRF24_REG{
	/* Memory Map */
	constexpr uint8_t CONFIG = 0x00;
	constexpr uint8_t EN_AA = 0x01;
	constexpr uint8_t EN_RXADDR = 0x02;
	constexpr uint8_t SETUP_AW = 0x03;
	constexpr uint8_t SETUP_RETR = 0x04;
	constexpr uint8_t RF_CH = 0x05;
	constexpr uint8_t RF_SETUP = 0x06;
	constexpr uint8_t STATUS = 0x07;
	constexpr uint8_t OBSERVE_TX = 0x08;
	constexpr uint8_t CD = 0x09;
	constexpr uint8_t RX_ADDR_P0 = 0x0A;
	constexpr uint8_t RX_ADDR_P1 = 0x0B;
	constexpr uint8_t RX_ADDR_P2 = 0x0C;
	constexpr uint8_t RX_ADDR_P3 = 0x0D;
	constexpr uint8_t RX_ADDR_P4 = 0x0E;
	constexpr uint8_t RX_ADDR_P5 = 0x0F;
	constexpr uint8_t TX_ADDR = 0x10;
	constexpr uint8_t RX_PW_P0 = 0x11;
	constexpr uint8_t RX_PW_P1 = 0x12;
	constexpr uint8_t RX_PW_P2 = 0x13;
	constexpr uint8_t RX_PW_P3 = 0x14;
	constexpr uint8_t RX_PW_P4 = 0x15;
	constexpr uint8_t RX_PW_P5 = 0x16;
	constexpr uint8_t FIFO_STATUS = 0x17;
	constexpr uint8_t DYNPD = 0x1C;
	constexpr uint8_t FEATURE = 0x1D;
};

namespace NRF24_INSTR{
	/* Instruction Mnemonics */
	constexpr uint8_t R_REGISTER = 0x00;
	constexpr uint8_t W_REGISTER = 0x20;
	constexpr uint8_t REGISTER_MASK = 0x1F;
	constexpr uint8_t ACTIVATE = 0x50;
	constexpr uint8_t R_RX_PL_WID = 0x60;
	constexpr uint8_t R_RX_PAYLOAD = 0x61;
	constexpr uint8_t W_TX_PAYLOAD = 0xA0;
	constexpr uint8_t W_ACK_PAYLOAD = 0xA8;
	constexpr uint8_t FLUSH_TX = 0xE1;
	constexpr uint8_t FLUSH_RX = 0xE2;
	constexpr uint8_t REUSE_TX_PL = 0xE3;
	constexpr uint8_t NOP = 0xFF;
};

#endif // NRF24L01_HEADERS_H_