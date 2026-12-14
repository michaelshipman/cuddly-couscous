#include "radio.h"
#include "board_config.h"

#include "stm32wlxx.h"
#include "stm32wlxx_ll_bus.h"
#include "stm32wlxx_ll_exti.h"
#include "stm32wlxx_ll_gpio.h"
#include "stm32wlxx_ll_pwr.h"
#include "stm32wlxx_ll_rcc.h"
#include "stm32wlxx_ll_spi.h"

#include <stddef.h>

#define RADIO_BUSY_TIMEOUT_LOOPS  1000000U
#define RADIO_SPI_TIMEOUT_LOOPS   100000U
#define RADIO_TX_BASE_ADDR        0x00U
#define RADIO_RX_BASE_ADDR        0x80U
#define RADIO_XTAL_FREQ_HZ        32000000ULL

static radio_lora_config_t s_lora_cfg;
static uint8_t s_tx_base_addr = RADIO_TX_BASE_ADDR;
static uint8_t s_rx_base_addr = RADIO_RX_BASE_ADDR;
static radio_status_t s_last_status;

/* Interrupt-driven IRQ state (deferred processing model, see radio.h).
 * s_irq_pending is set by the ISR and cleared by radio_process_irq();
 * s_pending_irq_flags accumulates radio IRQ flags seen by
 * radio_process_irq() until the application takes them. */
static volatile bool s_irq_pending = false;
static volatile uint16_t s_pending_irq_flags = 0U;
static radio_irq_callback_t s_irq_callback = NULL;

/* ==========================================================================
 * Low-level SUBGHZSPI Helpers
 * ========================================================================== */
static radio_err_t subghz_wait_busy(void) {
  uint32_t timeout = RADIO_BUSY_TIMEOUT_LOOPS;
  while (LL_PWR_IsActiveFlag_RFBUSY()) {
    if (--timeout == 0U) {
      return RADIO_ERR_BUSY;
    }
  }
  return RADIO_OK;
}

static radio_err_t subghz_spi_xfer(uint8_t tx, uint8_t *rx) {
  uint32_t timeout = RADIO_SPI_TIMEOUT_LOOPS;
  while (!LL_SPI_IsActiveFlag_TXE(SUBGHZSPI)) {
    if (--timeout == 0U) {
      return RADIO_ERR_TIMEOUT;
    }
  }

  LL_SPI_TransmitData8(SUBGHZSPI, tx);

  timeout = RADIO_SPI_TIMEOUT_LOOPS;
  while (!LL_SPI_IsActiveFlag_RXNE(SUBGHZSPI)) {
    if (--timeout == 0U) {
      return RADIO_ERR_TIMEOUT;
    }
  }

  uint8_t data = LL_SPI_ReceiveData8(SUBGHZSPI);
  if (rx != NULL) {
    *rx = data;
  }
  return RADIO_OK;
}

static radio_err_t subghz_wait_spi_idle(void) {
  uint32_t timeout = RADIO_SPI_TIMEOUT_LOOPS;
  while (LL_SPI_IsActiveFlag_BSY(SUBGHZSPI)) {
    if (--timeout == 0U) {
      return RADIO_ERR_TIMEOUT;
    }
  }
  return RADIO_OK;
}

static void subghz_record_status(uint8_t raw) {
  s_last_status.raw = raw;
  s_last_status.status_mode = (raw >> 4) & 0x07U;
  s_last_status.cmd_status = (raw >> 1) & 0x07U;
}

static radio_err_t subghz_write_cmd(uint8_t opcode, const uint8_t *params,
                                    uint8_t len) {
  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  LL_PWR_SelectSUBGHZSPI_NSS();

  err = subghz_spi_xfer(opcode, NULL);
  for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
    err = subghz_spi_xfer(params[i], NULL);
  }

  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }

  LL_PWR_UnselectSUBGHZSPI_NSS();

  if ((err == RADIO_OK) && (opcode != RADIO_CMD_SET_SLEEP)) {
    err = subghz_wait_busy();
  }
  return err;
}

static radio_err_t subghz_read_cmd(uint8_t opcode, uint8_t *out, uint8_t len) {
  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  LL_PWR_SelectSUBGHZSPI_NSS();

  uint8_t status_byte = 0U;
  err = subghz_spi_xfer(opcode, NULL);
  if (err == RADIO_OK) {
    /* First response byte after opcode is always the radio status byte */
    err = subghz_spi_xfer(RADIO_CMD_NOP, &status_byte);
  }
  if (err == RADIO_OK) {
    subghz_record_status(status_byte);
    for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
      err = subghz_spi_xfer(RADIO_CMD_NOP, &out[i]);
    }
  }

  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }

  LL_PWR_UnselectSUBGHZSPI_NSS();
  return err;
}

/* Convert milliseconds to SX126x/STM32WL RTC ticks (15.625 us per tick = 64 ticks/ms) */
static uint32_t ms_to_radio_ticks(uint32_t ms) {
  if (ms == 0U) {
    return 0U;
  }
  uint64_t ticks = (uint64_t)ms * 64ULL;
  if (ticks > 0xFFFFFEULL) {
    ticks = 0xFFFFFEULL;
  }
  return (uint32_t)ticks;
}

static void radio_rf_switch_init(void) {
  LL_AHB2_GRP1_EnableClock(BOARD_RF_SW_GPIO_CLK);

  LL_GPIO_InitTypeDef gpio = {0};
  gpio.Mode = LL_GPIO_MODE_OUTPUT;
  gpio.Speed = LL_GPIO_SPEED_FREQ_HIGH;
  gpio.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  gpio.Pull = LL_GPIO_PULL_NO;

  gpio.Pin = BOARD_RF_SW_RX_PIN;
  LL_GPIO_Init(BOARD_RF_SW_RX_PORT, &gpio);

  gpio.Pin = BOARD_RF_SW_TX_PIN;
  LL_GPIO_Init(BOARD_RF_SW_TX_PORT, &gpio);

  radio_set_rf_switch(RADIO_RF_SW_OFF);
}

static radio_err_t subghz_spi_init(void) {
  LL_APB3_GRP1_EnableClock(LL_APB3_GRP1_PERIPH_SUBGHZSPI);

  CLEAR_BIT(SUBGHZSPI->CR1, SPI_CR1_SPE);

  /* Master, full-duplex, CPOL=0, CPHA=0, MSB first, soft NSS, BR=PCLK3/8 (4 MHz) */
  WRITE_REG(SUBGHZSPI->CR1,
            (SPI_CR1_MSTR | SPI_CR1_SSI | SPI_CR1_BR_1 | SPI_CR1_SSM));

  /* 8-bit frame, RX FIFO threshold = 8-bit */
  WRITE_REG(SUBGHZSPI->CR2,
            (SPI_CR2_FRXTH | SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2));

  SET_BIT(SUBGHZSPI->CR1, SPI_CR1_SPE);

  LL_RCC_RF_DisableReset();
  LL_PWR_UnselectSUBGHZSPI_NSS();

  uint32_t timeout = RADIO_BUSY_TIMEOUT_LOOPS;
  while (LL_RCC_IsRFUnderReset()) {
    if (--timeout == 0U) {
      return RADIO_ERR_HW;
    }
  }

  /* Wake-up NSS pulse per RM0461 */
  LL_PWR_SelectSUBGHZSPI_NSS();
  timeout = RADIO_BUSY_TIMEOUT_LOOPS;
  while (LL_PWR_IsActiveFlag_RFBUSYMS()) {
    if (--timeout == 0U) {
      LL_PWR_UnselectSUBGHZSPI_NSS();
      return RADIO_ERR_BUSY;
    }
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();

  return subghz_wait_busy();
}

static radio_err_t radio_enable_tcxo(void) {
  uint8_t params[4];
  params[0] = BOARD_RADIO_TCXO_VOLTAGE;
  params[1] = (uint8_t)((BOARD_RADIO_TCXO_TIMEOUT >> 16) & 0xFFU);
  params[2] = (uint8_t)((BOARD_RADIO_TCXO_TIMEOUT >> 8) & 0xFFU);
  params[3] = (uint8_t)(BOARD_RADIO_TCXO_TIMEOUT & 0xFFU);

  radio_err_t err = subghz_write_cmd(RADIO_CMD_SET_TCXO_MODE, params, 4U);
  if (err != RADIO_OK) {
    return err;
  }

  LL_RCC_HSE_EnableTcxo();
  LL_RCC_HSE_Enable();

  uint32_t timeout = RADIO_BUSY_TIMEOUT_LOOPS;
  while (!LL_RCC_HSE_IsReady()) {
    if (--timeout == 0U) {
      return RADIO_ERR_TIMEOUT;
    }
  }
  return RADIO_OK;
}

static radio_err_t radio_set_regulator_mode(uint8_t mode) {
  return subghz_write_cmd(RADIO_CMD_SET_REGULATOR_MODE, &mode, 1U);
}

static radio_err_t radio_set_pa_config(bool high_power) {
  uint8_t params[4];
  if (high_power) {
    /* High-Power PA (RFO_HP, up to +22 dBm on Wio-E5) */
    params[0] = 0x04U; /* paDutyCycle */
    params[1] = 0x07U; /* hpMax */
    params[2] = 0x00U; /* deviceSel: HP PA */
    params[3] = 0x01U; /* paLUT */
  } else {
    /* Low-Power PA (RFO_LP, up to +14 dBm) */
    params[0] = 0x04U; /* paDutyCycle */
    params[1] = 0x00U; /* hpMax */
    params[2] = 0x01U; /* deviceSel: LP PA */
    params[3] = 0x01U; /* paLUT */
  }
  return subghz_write_cmd(RADIO_CMD_SET_PA_CONFIG, params, 4U);
}

static uint32_t lora_bw_to_hz(uint8_t bw) {
  switch (bw) {
  case RADIO_LORA_BW_7_8:
    return 7812U;
  case RADIO_LORA_BW_10_4:
    return 10417U;
  case RADIO_LORA_BW_15_6:
    return 15625U;
  case RADIO_LORA_BW_20_8:
    return 20833U;
  case RADIO_LORA_BW_31_25:
    return 31250U;
  case RADIO_LORA_BW_41_7:
    return 41667U;
  case RADIO_LORA_BW_62_5:
    return 62500U;
  case RADIO_LORA_BW_125:
    return 125000U;
  case RADIO_LORA_BW_250:
    return 250000U;
  case RADIO_LORA_BW_500:
    return 500000U;
  default:
    return 125000U;
  }
}

/* ==========================================================================
 * Public API
 * ========================================================================== */
void radio_default_lora_config(radio_lora_config_t *cfg) {
  if (cfg == NULL) {
    return;
  }
  cfg->frequency_hz = BOARD_RADIO_DEFAULT_FREQ;
  cfg->tx_power_dbm = BOARD_RADIO_USE_HP_PA ? 22 : 14;
  cfg->pa_ramp_time = RADIO_PA_RAMP_200U;
  cfg->spreading_factor = 10U;
  cfg->bandwidth = RADIO_LORA_BW_125;
  cfg->coding_rate = RADIO_LORA_CR_4_8;
  cfg->low_data_rate_opt = 0xFFU; /* auto */
  cfg->preamble_len = 15U;
  cfg->header_type = RADIO_LORA_HEADER_EXPLICIT;
  cfg->crc_on = RADIO_LORA_CRC_ON;
  cfg->invert_iq = RADIO_LORA_IQ_STANDARD;
  cfg->sync_word = RADIO_SYNC_WORD_PRIVATE;
  cfg->rx_boosted = true;
}

void radio_set_rf_switch(radio_rf_sw_mode_t mode) {
  switch (mode) {
  case RADIO_RF_SW_RX:
    LL_GPIO_SetOutputPin(BOARD_RF_SW_RX_PORT, BOARD_RF_SW_RX_PIN);
    LL_GPIO_ResetOutputPin(BOARD_RF_SW_TX_PORT, BOARD_RF_SW_TX_PIN);
    break;
  case RADIO_RF_SW_TX:
    LL_GPIO_ResetOutputPin(BOARD_RF_SW_RX_PORT, BOARD_RF_SW_RX_PIN);
    LL_GPIO_SetOutputPin(BOARD_RF_SW_TX_PORT, BOARD_RF_SW_TX_PIN);
    break;
  case RADIO_RF_SW_OFF:
  default:
    LL_GPIO_ResetOutputPin(BOARD_RF_SW_RX_PORT, BOARD_RF_SW_RX_PIN);
    LL_GPIO_ResetOutputPin(BOARD_RF_SW_TX_PORT, BOARD_RF_SW_TX_PIN);
    break;
  }
}

radio_err_t radio_init(const radio_lora_config_t *cfg) {
  if (cfg != NULL) {
    s_lora_cfg = *cfg;
  } else {
    radio_default_lora_config(&s_lora_cfg);
  }

  radio_rf_switch_init();

  radio_err_t err = subghz_spi_init();
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_standby(RADIO_STDBY_RC);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_enable_tcxo();
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_regulator_mode(BOARD_RADIO_USE_DCDC ? RADIO_REGULATOR_DCDC
                                                      : RADIO_REGULATOR_LDO);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_calibrate(RADIO_CAL_ALL);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_calibrate_image(s_lora_cfg.frequency_hz);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_buffer_base_addr(RADIO_TX_BASE_ADDR, RADIO_RX_BASE_ADDR);
  if (err != RADIO_OK) {
    return err;
  }

  uint8_t pkt_type = RADIO_PACKET_TYPE_LORA;
  err = subghz_write_cmd(RADIO_CMD_SET_PACKET_TYPE, &pkt_type, 1U);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_frequency(s_lora_cfg.frequency_hz);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_pa_config(BOARD_RADIO_USE_HP_PA != 0);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_tx_power(s_lora_cfg.tx_power_dbm, s_lora_cfg.pa_ramp_time);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_lora_modulation(s_lora_cfg.spreading_factor,
                                  s_lora_cfg.bandwidth, s_lora_cfg.coding_rate,
                                  s_lora_cfg.low_data_rate_opt);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_lora_packet_params(s_lora_cfg.preamble_len,
                                     s_lora_cfg.header_type, 0xFFU,
                                     s_lora_cfg.crc_on, s_lora_cfg.invert_iq);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_sync_word(s_lora_cfg.sync_word);
  if (err != RADIO_OK) {
    return err;
  }

  uint8_t symb_timeout = 0U;
  err = subghz_write_cmd(RADIO_CMD_SET_LORA_SYMB_NUM_TIMEOUT, &symb_timeout,
                         1U);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_rx_boosted(s_lora_cfg.rx_boosted);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_set_rx_tx_fallback_mode(RADIO_FALLBACK_STDBY_XOSC);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_clear_device_errors();
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_clear_irq(RADIO_IRQ_ALL);
  if (err != RADIO_OK) {
    return err;
  }

  uint16_t irq_mask = RADIO_IRQ_TX_DONE | RADIO_IRQ_RX_DONE |
                      RADIO_IRQ_TIMEOUT | RADIO_IRQ_CRC_ERR |
                      RADIO_IRQ_HEADER_ERR | RADIO_IRQ_CAD_DONE |
                      RADIO_IRQ_CAD_DETECTED;
  err = radio_set_dio_irq_params(irq_mask, irq_mask, RADIO_IRQ_NONE,
                                 RADIO_IRQ_NONE);
  return err;
}

radio_err_t radio_set_sleep(bool warm_start) {
  radio_set_rf_switch(RADIO_RF_SW_OFF);
  uint8_t cfg = warm_start ? RADIO_SLEEP_WARM_START : RADIO_SLEEP_COLD_START;
  return subghz_write_cmd(RADIO_CMD_SET_SLEEP, &cfg, 1U);
}

radio_err_t radio_set_standby(uint8_t mode) {
  radio_set_rf_switch(RADIO_RF_SW_OFF);
  return subghz_write_cmd(RADIO_CMD_SET_STANDBY, &mode, 1U);
}

radio_err_t radio_set_fs(void) {
  return subghz_write_cmd(RADIO_CMD_SET_FS, NULL, 0U);
}

radio_err_t radio_calibrate(uint8_t calib_mask) {
  return subghz_write_cmd(RADIO_CMD_CALIBRATE, &calib_mask, 1U);
}

radio_err_t radio_calibrate_image(uint32_t freq_hz) {
  uint8_t params[2];
  if (freq_hz > 900000000U) {
    params[0] = RADIO_CAL_IMG_902_928_MHZ_1;
    params[1] = RADIO_CAL_IMG_902_928_MHZ_2;
  } else if (freq_hz > 850000000U) {
    params[0] = RADIO_CAL_IMG_863_870_MHZ_1;
    params[1] = RADIO_CAL_IMG_863_870_MHZ_2;
  } else if (freq_hz > 770000000U) {
    params[0] = RADIO_CAL_IMG_779_787_MHZ_1;
    params[1] = RADIO_CAL_IMG_779_787_MHZ_2;
  } else if (freq_hz > 460000000U) {
    params[0] = RADIO_CAL_IMG_470_510_MHZ_1;
    params[1] = RADIO_CAL_IMG_470_510_MHZ_2;
  } else {
    params[0] = RADIO_CAL_IMG_430_440_MHZ_1;
    params[1] = RADIO_CAL_IMG_430_440_MHZ_2;
  }
  return subghz_write_cmd(RADIO_CMD_CALIBRATE_IMAGE, params, 2U);
}

radio_err_t radio_set_rx_tx_fallback_mode(uint8_t mode) {
  return subghz_write_cmd(RADIO_CMD_SET_RX_TX_FALLBACK_MODE, &mode, 1U);
}

radio_err_t radio_set_frequency(uint32_t freq_hz) {
  uint32_t pll_freq =
      (uint32_t)(((uint64_t)freq_hz << 25) / RADIO_XTAL_FREQ_HZ);
  uint8_t params[4] = {
      (uint8_t)((pll_freq >> 24) & 0xFFU),
      (uint8_t)((pll_freq >> 16) & 0xFFU),
      (uint8_t)((pll_freq >> 8) & 0xFFU),
      (uint8_t)(pll_freq & 0xFFU),
  };
  radio_err_t err = subghz_write_cmd(RADIO_CMD_SET_RF_FREQUENCY, params, 4U);
  if (err == RADIO_OK) {
    s_lora_cfg.frequency_hz = freq_hz;
  }
  return err;
}

radio_err_t radio_set_tx_power(int8_t power_dbm, uint8_t ramp_time) {
#if BOARD_RADIO_USE_HP_PA
  if (power_dbm > 22) {
    power_dbm = 22;
  } else if (power_dbm < -9) {
    power_dbm = -9;
  }
#else
  if (power_dbm > 14) {
    power_dbm = 14;
  } else if (power_dbm < -17) {
    power_dbm = -17;
  }
#endif
  uint8_t params[2] = {(uint8_t)power_dbm, ramp_time};
  radio_err_t err = subghz_write_cmd(RADIO_CMD_SET_TX_PARAMS, params, 2U);
  if (err == RADIO_OK) {
    s_lora_cfg.tx_power_dbm = power_dbm;
    s_lora_cfg.pa_ramp_time = ramp_time;
  }
  return err;
}

radio_err_t radio_set_lora_modulation(uint8_t sf, uint8_t bw, uint8_t cr,
                                      uint8_t ldro) {
  if ((sf < 5U) || (sf > 12U) || (cr < RADIO_LORA_CR_4_5) ||
      (cr > RADIO_LORA_CR_4_8)) {
    return RADIO_ERR_PARAM;
  }

  uint8_t effective_ldro = ldro;
  if (ldro == 0xFFU) {
    /* Enable LDRO automatically when symbol duration >= 16.38 ms */
    uint32_t bw_hz = lora_bw_to_hz(bw);
    uint64_t sym_us = ((uint64_t)1U << sf) * 1000000ULL / bw_hz;
    effective_ldro = (sym_us >= 16380ULL) ? 1U : 0U;
  }

  uint8_t params[4] = {sf, bw, cr, effective_ldro};
  radio_err_t err =
      subghz_write_cmd(RADIO_CMD_SET_MODULATION_PARAMS, params, 4U);
  if (err == RADIO_OK) {
    s_lora_cfg.spreading_factor = sf;
    s_lora_cfg.bandwidth = bw;
    s_lora_cfg.coding_rate = cr;
    s_lora_cfg.low_data_rate_opt = effective_ldro;
  }
  return err;
}

radio_err_t radio_set_lora_packet_params(uint16_t preamble_len,
                                         uint8_t header_type,
                                         uint8_t payload_len, uint8_t crc_on,
                                         uint8_t invert_iq) {
  uint8_t params[6] = {
      (uint8_t)((preamble_len >> 8) & 0xFFU),
      (uint8_t)(preamble_len & 0xFFU),
      header_type,
      payload_len,
      crc_on,
      invert_iq,
  };
  return subghz_write_cmd(RADIO_CMD_SET_PACKET_PARAMS, params, 6U);
}

radio_err_t radio_set_sync_word(uint16_t sync_word) {
  uint8_t buf[2] = {
      (uint8_t)((sync_word >> 8) & 0xFFU),
      (uint8_t)(sync_word & 0xFFU),
  };
  radio_err_t err = radio_write_reg(RADIO_REG_LORA_SYNC_WORD_MSB, buf, 2U);
  if (err == RADIO_OK) {
    s_lora_cfg.sync_word = sync_word;
  }
  return err;
}

radio_err_t radio_set_rx_boosted(bool enable) {
  uint8_t val = enable ? RADIO_RX_GAIN_BOOSTED : RADIO_RX_GAIN_POWER_SAVING;
  radio_err_t err = radio_write_reg(RADIO_REG_RX_GAIN, &val, 1U);
  if (err == RADIO_OK) {
    s_lora_cfg.rx_boosted = enable;
  }
  return err;
}

radio_err_t radio_set_buffer_base_addr(uint8_t tx_base, uint8_t rx_base) {
  uint8_t params[2] = {tx_base, rx_base};
  radio_err_t err =
      subghz_write_cmd(RADIO_CMD_SET_BUFFER_BASE_ADDRESS, params, 2U);
  if (err == RADIO_OK) {
    s_tx_base_addr = tx_base;
    s_rx_base_addr = rx_base;
  }
  return err;
}

radio_err_t radio_set_dio_irq_params(uint16_t irq_mask, uint16_t dio1_mask,
                                     uint16_t dio2_mask, uint16_t dio3_mask) {
  uint8_t params[8] = {
      (uint8_t)((irq_mask >> 8) & 0xFFU),  (uint8_t)(irq_mask & 0xFFU),
      (uint8_t)((dio1_mask >> 8) & 0xFFU), (uint8_t)(dio1_mask & 0xFFU),
      (uint8_t)((dio2_mask >> 8) & 0xFFU), (uint8_t)(dio2_mask & 0xFFU),
      (uint8_t)((dio3_mask >> 8) & 0xFFU), (uint8_t)(dio3_mask & 0xFFU),
  };
  return subghz_write_cmd(RADIO_CMD_SET_DIO_IRQ_PARAMS, params, 8U);
}

radio_err_t radio_set_cad_params(uint8_t symb_num, uint8_t det_peak,
                                 uint8_t det_min, uint8_t exit_mode,
                                 uint32_t timeout_ms) {
  uint32_t ticks = ms_to_radio_ticks(timeout_ms);
  uint8_t params[7] = {
      symb_num,
      det_peak,
      det_min,
      exit_mode,
      (uint8_t)((ticks >> 16) & 0xFFU),
      (uint8_t)((ticks >> 8) & 0xFFU),
      (uint8_t)(ticks & 0xFFU),
  };
  return subghz_write_cmd(RADIO_CMD_SET_CAD_PARAMS, params, 7U);
}

radio_err_t radio_transmit(const uint8_t *data, uint8_t len,
                           uint32_t timeout_ms) {
  if ((data == NULL) || (len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  radio_err_t err = radio_set_lora_packet_params(
      s_lora_cfg.preamble_len, s_lora_cfg.header_type, len, s_lora_cfg.crc_on,
      s_lora_cfg.invert_iq);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_write_buffer(s_tx_base_addr, data, len);
  if (err != RADIO_OK) {
    return err;
  }

  err = radio_clear_irq(RADIO_IRQ_TX_DONE | RADIO_IRQ_TIMEOUT);
  if (err != RADIO_OK) {
    return err;
  }

  radio_set_rf_switch(RADIO_RF_SW_TX);

  uint32_t ticks = ms_to_radio_ticks(timeout_ms);
  uint8_t params[3] = {
      (uint8_t)((ticks >> 16) & 0xFFU),
      (uint8_t)((ticks >> 8) & 0xFFU),
      (uint8_t)(ticks & 0xFFU),
  };
  return subghz_write_cmd(RADIO_CMD_SET_TX, params, 3U);
}

radio_err_t radio_transmit_blocking(const uint8_t *data, uint8_t len,
                                    uint32_t timeout_ms) {
  radio_err_t err = radio_transmit(data, len, timeout_ms);
  if (err != RADIO_OK) {
    radio_set_rf_switch(RADIO_RF_SW_OFF);
    return err;
  }

  uint32_t polls = RADIO_BUSY_TIMEOUT_LOOPS;
  uint16_t irq = 0U;
  while (polls-- > 0U) {
    err = radio_get_irq_status(&irq);
    if (err != RADIO_OK) {
      radio_set_rf_switch(RADIO_RF_SW_OFF);
      return err;
    }
    if ((irq & RADIO_IRQ_TX_DONE) != 0U) {
      (void)radio_clear_irq(RADIO_IRQ_TX_DONE | RADIO_IRQ_TIMEOUT);
      radio_set_rf_switch(RADIO_RF_SW_OFF);
      return RADIO_OK;
    }
    if ((irq & RADIO_IRQ_TIMEOUT) != 0U) {
      (void)radio_clear_irq(RADIO_IRQ_TIMEOUT);
      radio_set_rf_switch(RADIO_RF_SW_OFF);
      return RADIO_ERR_TIMEOUT;
    }
  }

  radio_set_rf_switch(RADIO_RF_SW_OFF);
  return RADIO_ERR_TIMEOUT;
}

radio_err_t radio_start_rx(uint32_t timeout_ms) {
  radio_err_t err = radio_clear_irq(RADIO_IRQ_RX_DONE | RADIO_IRQ_CRC_ERR |
                                    RADIO_IRQ_HEADER_ERR | RADIO_IRQ_TIMEOUT);
  if (err != RADIO_OK) {
    return err;
  }

  radio_set_rf_switch(RADIO_RF_SW_RX);

  uint32_t ticks = (timeout_ms == RADIO_RX_CONTINUOUS)
                       ? RADIO_RX_CONTINUOUS
                       : ms_to_radio_ticks(timeout_ms);
  uint8_t params[3] = {
      (uint8_t)((ticks >> 16) & 0xFFU),
      (uint8_t)((ticks >> 8) & 0xFFU),
      (uint8_t)(ticks & 0xFFU),
  };
  return subghz_write_cmd(RADIO_CMD_SET_RX, params, 3U);
}

radio_err_t radio_read_rx_packet(uint8_t *buf, uint8_t max_len,
                                 radio_rx_info_t *info) {
  if ((buf == NULL) || (max_len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  uint8_t rx_buf_stat[2] = {0U, 0U};
  radio_err_t err =
      subghz_read_cmd(RADIO_CMD_GET_RX_BUFFER_STATUS, rx_buf_stat, 2U);
  if (err != RADIO_OK) {
    return err;
  }

  uint8_t payload_len = rx_buf_stat[0];
  uint8_t start_offset = rx_buf_stat[1];
  if (payload_len == 0U) {
    return RADIO_ERR_NO_DATA;
  }

  uint8_t read_len = (payload_len > max_len) ? max_len : payload_len;
  err = radio_read_buffer(start_offset, buf, read_len);
  if (err != RADIO_OK) {
    return err;
  }

  if (info != NULL) {
    info->length = payload_len;
    (void)radio_get_packet_status(info);
  }
  return RADIO_OK;
}

radio_err_t radio_start_cad(void) {
  radio_set_rf_switch(RADIO_RF_SW_RX);
  return subghz_write_cmd(RADIO_CMD_SET_CAD, NULL, 0U);
}

radio_err_t radio_set_tx_continuous_wave(void) {
  radio_set_rf_switch(RADIO_RF_SW_TX);
  return subghz_write_cmd(RADIO_CMD_SET_TX_CONTINUOUS_WAVE, NULL, 0U);
}

radio_err_t radio_get_status(radio_status_t *out) {
  uint8_t raw = 0U;
  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  LL_PWR_SelectSUBGHZSPI_NSS();
  err = subghz_spi_xfer(RADIO_CMD_GET_STATUS, NULL);
  if (err == RADIO_OK) {
    err = subghz_spi_xfer(RADIO_CMD_NOP, &raw);
  }
  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();

  if (err == RADIO_OK) {
    subghz_record_status(raw);
    if (out != NULL) {
      *out = s_last_status;
    }
  }
  return err;
}

radio_err_t radio_get_irq_status(uint16_t *irq_flags) {
  if (irq_flags == NULL) {
    return RADIO_ERR_PARAM;
  }
  uint8_t raw[2] = {0U, 0U};
  radio_err_t err = subghz_read_cmd(RADIO_CMD_GET_IRQ_STATUS, raw, 2U);
  if (err == RADIO_OK) {
    *irq_flags = (uint16_t)(((uint16_t)raw[0] << 8) | raw[1]);
  }
  return err;
}

radio_err_t radio_clear_irq(uint16_t irq_mask) {
  uint8_t params[2] = {
      (uint8_t)((irq_mask >> 8) & 0xFFU),
      (uint8_t)(irq_mask & 0xFFU),
  };
  return subghz_write_cmd(RADIO_CMD_CLEAR_IRQ_STATUS, params, 2U);
}

radio_err_t radio_get_device_errors(uint16_t *errors) {
  if (errors == NULL) {
    return RADIO_ERR_PARAM;
  }
  uint8_t raw[2] = {0U, 0U};
  radio_err_t err = subghz_read_cmd(RADIO_CMD_GET_DEVICE_ERRORS, raw, 2U);
  if (err == RADIO_OK) {
    *errors = (uint16_t)(((uint16_t)raw[0] << 8) | raw[1]);
  }
  return err;
}

radio_err_t radio_clear_device_errors(void) {
  uint8_t params[2] = {0x00U, 0x00U};
  return subghz_write_cmd(RADIO_CMD_CLEAR_DEVICE_ERRORS, params, 2U);
}

radio_err_t radio_get_rssi_inst(int16_t *rssi_dbm) {
  if (rssi_dbm == NULL) {
    return RADIO_ERR_PARAM;
  }
  uint8_t raw = 0U;
  radio_err_t err = subghz_read_cmd(RADIO_CMD_GET_RSSI_INST, &raw, 1U);
  if (err == RADIO_OK) {
    *rssi_dbm = -(int16_t)(raw / 2U);
  }
  return err;
}

radio_err_t radio_get_packet_status(radio_rx_info_t *info) {
  if (info == NULL) {
    return RADIO_ERR_PARAM;
  }
  uint8_t raw[3] = {0U, 0U, 0U};
  radio_err_t err = subghz_read_cmd(RADIO_CMD_GET_PACKET_STATUS, raw, 3U);
  if (err == RADIO_OK) {
    info->rssi_pkt_dbm = -(int16_t)(raw[0] / 2U);
    info->snr_pkt_db = (int8_t)((int8_t)raw[1] / 4);
    info->signal_rssi_dbm = -(int16_t)(raw[2] / 2U);
  }
  return err;
}

/* ==========================================================================
 * Interrupt-Driven IRQ Support (deferred processing model)
 *
 * The STM32WL radio core raises its IRQ output on EXTI line 44 (RM0461),
 * delivered on SUBGHZ_Radio_IRQn (= 50, stm32wle5xx.h). EXTI line 44 is
 * internally connected to the radio (no GPIO muxing) and is configured for
 * rising-edge interrupts.
 *
 * Design choice: the ISR performs no SUBGHZSPI traffic. It only clears the
 * EXTI pending bit and sets s_irq_pending. All GET_IRQ_STATUS /
 * CLEAR_IRQ_STATUS transfers happen in radio_process_irq(), called from the
 * main loop. This keeps the ISR deterministic and short, and completely
 * avoids SUBGHZSPI re-entrancy between the ISR and the blocking/polling
 * APIs the main loop may be using.
 * ========================================================================== */

void radio_enable_irq(uint32_t preempt_priority) {
  /* Rising-edge interrupt on the internal radio EXTI line 44. */
  LL_EXTI_EnableRisingTrig_32_63(LL_EXTI_LINE_44);
  LL_EXTI_ClearFlag_32_63(LL_EXTI_LINE_44);
  LL_EXTI_EnableIT_32_63(LL_EXTI_LINE_44);

  NVIC_ClearPendingIRQ(SUBGHZ_Radio_IRQn);
  NVIC_SetPriority(SUBGHZ_Radio_IRQn,
                   NVIC_EncodePriority(NVIC_GetPriorityGrouping(),
                                       preempt_priority, 0U));
  NVIC_EnableIRQ(SUBGHZ_Radio_IRQn);
}

void radio_disable_irq(void) {
  LL_EXTI_DisableIT_32_63(LL_EXTI_LINE_44);
  NVIC_DisableIRQ(SUBGHZ_Radio_IRQn);
  NVIC_ClearPendingIRQ(SUBGHZ_Radio_IRQn);
  LL_EXTI_ClearFlag_32_63(LL_EXTI_LINE_44);
}

void radio_set_irq_callback(radio_irq_callback_t cb) {
  s_irq_callback = cb;
}

bool radio_has_pending_irq(void) {
  return s_irq_pending;
}

uint16_t radio_take_pending_irq(void) {
  uint16_t flags = s_pending_irq_flags;
  s_pending_irq_flags = 0U;
  return flags;
}

void SUBGHZ_Radio_IRQHandler(void) {
  /* Deferred pattern: acknowledge the EXTI line and defer all radio SPI
   * work to radio_process_irq() in thread context. */
  if (LL_EXTI_IsActiveFlag_32_63(LL_EXTI_LINE_44) != 0U) {
    LL_EXTI_ClearFlag_32_63(LL_EXTI_LINE_44);
    s_irq_pending = true;
  }
}

radio_err_t radio_process_irq(void) {
  if (!s_irq_pending) {
    return RADIO_OK;
  }

  /* Clear the flag first: an EXTI arriving during the SPI transfers below
   * re-sets s_irq_pending and is handled on the next call, so no event is
   * lost. */
  s_irq_pending = false;

  uint16_t irq_flags = 0U;
  radio_err_t err = radio_get_irq_status(&irq_flags);
  if (err != RADIO_OK) {
    return err;
  }

  if (irq_flags == RADIO_IRQ_NONE) {
    return RADIO_OK;
  }

  /* Clear exactly the flags we read (same pattern as the vendor HAL's
   * HAL_SUBGHZ_IRQHandler). */
  err = radio_clear_irq(irq_flags);
  if (err != RADIO_OK) {
    return err;
  }

  /* Return the RF switch to OFF on terminal transmit events. */
  if ((irq_flags & (RADIO_IRQ_TX_DONE | RADIO_IRQ_TIMEOUT)) != 0U) {
    radio_set_rf_switch(RADIO_RF_SW_OFF);
  }

  /* On RX_DONE, only turn the switch off once the radio has actually left
   * RX (single-packet RX falling back to STDBY_XOSC, etc.); continuous RX
   * must keep the switch on for the next packet. */
  if ((irq_flags & RADIO_IRQ_RX_DONE) != 0U) {
    radio_status_t status;
    if ((radio_get_status(&status) == RADIO_OK) &&
        (status.status_mode != RADIO_MODE_RX)) {
      radio_set_rf_switch(RADIO_RF_SW_OFF);
    }
  }

  s_pending_irq_flags |= irq_flags;

  if (s_irq_callback != NULL) {
    s_irq_callback(irq_flags);
  }

  return RADIO_OK;
}

radio_err_t radio_write_reg(uint16_t addr, const uint8_t *data, uint8_t len) {
  if ((data == NULL) || (len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  LL_PWR_SelectSUBGHZSPI_NSS();
  err = subghz_spi_xfer(RADIO_CMD_WRITE_REGISTER, NULL);
  if (err == RADIO_OK) {
    err = subghz_spi_xfer((uint8_t)((addr >> 8) & 0xFFU), NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_spi_xfer((uint8_t)(addr & 0xFFU), NULL);
  }
  for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
    err = subghz_spi_xfer(data[i], NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();

  return (err == RADIO_OK) ? subghz_wait_busy() : err;
}

radio_err_t radio_read_reg(uint16_t addr, uint8_t *data, uint8_t len) {
  if ((data == NULL) || (len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  uint8_t status_byte = 0U;
  LL_PWR_SelectSUBGHZSPI_NSS();
  err = subghz_spi_xfer(RADIO_CMD_READ_REGISTER, NULL);
  if (err == RADIO_OK) {
    err = subghz_spi_xfer((uint8_t)((addr >> 8) & 0xFFU), NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_spi_xfer((uint8_t)(addr & 0xFFU), NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_spi_xfer(RADIO_CMD_NOP, &status_byte);
  }
  if (err == RADIO_OK) {
    subghz_record_status(status_byte);
    for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
      err = subghz_spi_xfer(RADIO_CMD_NOP, &data[i]);
    }
  }
  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();
  return err;
}

radio_err_t radio_write_buffer(uint8_t offset, const uint8_t *data,
                               uint8_t len) {
  if ((data == NULL) || (len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  LL_PWR_SelectSUBGHZSPI_NSS();
  err = subghz_spi_xfer(RADIO_CMD_WRITE_BUFFER, NULL);
  if (err == RADIO_OK) {
    err = subghz_spi_xfer(offset, NULL);
  }
  for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
    err = subghz_spi_xfer(data[i], NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();

  return (err == RADIO_OK) ? subghz_wait_busy() : err;
}

radio_err_t radio_read_buffer(uint8_t offset, uint8_t *data, uint8_t len) {
  if ((data == NULL) || (len == 0U)) {
    return RADIO_ERR_PARAM;
  }

  radio_err_t err = subghz_wait_busy();
  if (err != RADIO_OK) {
    return err;
  }

  uint8_t status_byte = 0U;
  LL_PWR_SelectSUBGHZSPI_NSS();
  err = subghz_spi_xfer(RADIO_CMD_READ_BUFFER, NULL);
  if (err == RADIO_OK) {
    err = subghz_spi_xfer(offset, NULL);
  }
  if (err == RADIO_OK) {
    err = subghz_spi_xfer(RADIO_CMD_NOP, &status_byte);
  }
  if (err == RADIO_OK) {
    subghz_record_status(status_byte);
    for (uint8_t i = 0U; (i < len) && (err == RADIO_OK); i++) {
      err = subghz_spi_xfer(RADIO_CMD_NOP, &data[i]);
    }
  }
  if (err == RADIO_OK) {
    err = subghz_wait_spi_idle();
  }
  LL_PWR_UnselectSUBGHZSPI_NSS();
  return err;
}

const char *radio_status_mode_str(uint8_t mode) {
  switch (mode) {
  case RADIO_MODE_STDBY_RC:
    return "STDBY_RC";
  case RADIO_MODE_STDBY_XOSC:
    return "STDBY_XOSC";
  case RADIO_MODE_FS:
    return "FS";
  case RADIO_MODE_RX:
    return "RX";
  case RADIO_MODE_TX:
    return "TX";
  default:
    return "UNKNOWN";
  }
}

const char *radio_cmd_status_str(uint8_t cmd_status) {
  switch (cmd_status) {
  case RADIO_CMD_STATUS_DATA_AVAILABLE:
    return "DATA_AVAIL";
  case RADIO_CMD_STATUS_TIMEOUT:
    return "TIMEOUT";
  case RADIO_CMD_STATUS_PROCESSING_ERR:
    return "PROC_ERR";
  case RADIO_CMD_STATUS_EXEC_FAIL:
    return "EXEC_FAIL";
  case RADIO_CMD_STATUS_TX_DONE:
    return "TX_DONE";
  default:
    return "OK";
  }
}
