#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "stm32wlxx_ll_bus.h"
#include "stm32wlxx_ll_gpio.h"

/*
 * Board-level hardware configuration.
 * Keep peripheral drivers generic by pulling board-specific pinouts,
 * RF switch topology, TCXO, and PA defaults from here.
 *
 * Currently defines T1100 (Seeed Studio Wio-E5 / STM32WLE5JCIx).
 */

#if defined(TARGET_T1100) || !defined(BOARD_CONFIG_DEFINED)
#define BOARD_CONFIG_DEFINED

/* LPUART1 (PC0 = TX, PC1 = RX on Wio-E5 / T1100) */
#define BOARD_LPUART_GPIO_CLK     LL_AHB2_GRP1_PERIPH_GPIOC
#define BOARD_LPUART_GPIO_PORT    GPIOC
#define BOARD_LPUART_TX_PIN       LL_GPIO_PIN_1
#define BOARD_LPUART_RX_PIN       LL_GPIO_PIN_0
#define BOARD_LPUART_GPIO_AF      LL_GPIO_AF_8
#define BOARD_LPUART_BAUDRATE     115200U

/*
 * Wio-E5 internal RF switch control:
 *   PA4 = 1, PA5 = 0 -> RX
 *   PA4 = 0, PA5 = 1 -> TX (RFO_HP)
 *   PA4 = 0, PA5 = 0 -> Off / Standby / Sleep
 */
#define BOARD_RF_SW_GPIO_CLK      LL_AHB2_GRP1_PERIPH_GPIOA
#define BOARD_RF_SW_RX_PORT       GPIOA
#define BOARD_RF_SW_RX_PIN        LL_GPIO_PIN_4
#define BOARD_RF_SW_TX_PORT       GPIOA
#define BOARD_RF_SW_TX_PIN        LL_GPIO_PIN_5

/* Wio-E5 uses a 32 MHz TCXO powered by DIO3 (PB0-VDD_TCXO) at 1.7 V */
#define BOARD_RADIO_TCXO_VOLTAGE  0x01U   /* RADIO_TCXO_CTRL_1_7V */
#define BOARD_RADIO_TCXO_TIMEOUT  640U    /* 640 * 15.625 us = 10 ms */

/* Wio-E5 uses DC-DC regulator and High-Power PA (RFO_HP, up to +22 dBm) */
#define BOARD_RADIO_USE_DCDC      1
#define BOARD_RADIO_USE_HP_PA     1
#define BOARD_RADIO_DEFAULT_FREQ  915000000U

#endif

#endif /* BOARD_CONFIG_H */
