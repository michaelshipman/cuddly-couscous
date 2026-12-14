#ifndef RADIO_H
#define RADIO_H

#include <stdbool.h>
#include <stdint.h>

/* ==========================================================================
 * Return Codes
 * ========================================================================== */
typedef enum {
  RADIO_OK = 0,
  RADIO_ERR_TIMEOUT = -1,
  RADIO_ERR_PARAM = -2,
  RADIO_ERR_BUSY = -3,
  RADIO_ERR_NO_DATA = -4,
  RADIO_ERR_HW = -5,
} radio_err_t;

/* ==========================================================================
 * STM32WL SUBGHZ / SX126x Opcodes (RM0461 Table 35)
 * ========================================================================== */
#define RADIO_CMD_NOP                         0x00U
#define RADIO_CMD_CLEAR_IRQ_STATUS            0x02U
#define RADIO_CMD_CLEAR_DEVICE_ERRORS         0x07U
#define RADIO_CMD_SET_DIO_IRQ_PARAMS          0x08U
#define RADIO_CMD_WRITE_REGISTER              0x0DU
#define RADIO_CMD_WRITE_BUFFER                0x0EU
#define RADIO_CMD_GET_STATS                   0x10U
#define RADIO_CMD_GET_PACKET_TYPE             0x11U
#define RADIO_CMD_GET_IRQ_STATUS              0x12U
#define RADIO_CMD_GET_RX_BUFFER_STATUS        0x13U
#define RADIO_CMD_GET_PACKET_STATUS           0x14U
#define RADIO_CMD_GET_RSSI_INST               0x15U
#define RADIO_CMD_GET_DEVICE_ERRORS           0x17U
#define RADIO_CMD_READ_REGISTER               0x1DU
#define RADIO_CMD_READ_BUFFER                 0x1EU
#define RADIO_CMD_SET_RX                      0x82U
#define RADIO_CMD_SET_TX                      0x83U
#define RADIO_CMD_SET_SLEEP                   0x84U
#define RADIO_CMD_SET_RF_FREQUENCY            0x86U
#define RADIO_CMD_SET_CAD_PARAMS              0x88U
#define RADIO_CMD_CALIBRATE                   0x89U
#define RADIO_CMD_SET_PACKET_TYPE             0x8AU
#define RADIO_CMD_SET_MODULATION_PARAMS       0x8BU
#define RADIO_CMD_SET_PACKET_PARAMS           0x8CU
#define RADIO_CMD_SET_TX_PARAMS               0x8EU
#define RADIO_CMD_SET_BUFFER_BASE_ADDRESS     0x8FU
#define RADIO_CMD_SET_RX_TX_FALLBACK_MODE     0x93U
#define RADIO_CMD_SET_RX_DUTY_CYCLE           0x94U
#define RADIO_CMD_SET_PA_CONFIG               0x95U
#define RADIO_CMD_SET_REGULATOR_MODE          0x96U
#define RADIO_CMD_SET_TCXO_MODE               0x97U
#define RADIO_CMD_CALIBRATE_IMAGE             0x98U
#define RADIO_CMD_SET_DIO2_AS_RF_SWITCH_CTRL  0x9DU
#define RADIO_CMD_SET_STOP_TIMER_ON_PREAMBLE  0x9FU
#define RADIO_CMD_SET_LORA_SYMB_NUM_TIMEOUT   0xA0U
#define RADIO_CMD_GET_STATUS                  0xC0U
#define RADIO_CMD_SET_FS                      0xC1U
#define RADIO_CMD_SET_STANDBY                 0x80U
#define RADIO_CMD_SET_CAD                     0xC5U
#define RADIO_CMD_SET_TX_CONTINUOUS_WAVE      0xD1U
#define RADIO_CMD_SET_TX_INFINITE_PREAMBLE    0xD2U

/* ==========================================================================
 * Key Registers
 * ========================================================================== */
#define RADIO_REG_LORA_SYNC_WORD_MSB          0x0740U
#define RADIO_REG_LORA_SYNC_WORD_LSB          0x0741U
#define RADIO_REG_RX_GAIN                     0x08ACU
#define RADIO_REG_OCP_CONFIG                  0x08E7U

#define RADIO_RX_GAIN_POWER_SAVING            0x94U
#define RADIO_RX_GAIN_BOOSTED                 0x96U

#define RADIO_SYNC_WORD_PUBLIC                0x3444U
#define RADIO_SYNC_WORD_PRIVATE               0x1424U

/* ==========================================================================
 * Operational Constants
 * ========================================================================== */
#define RADIO_PACKET_TYPE_GFSK                0x00U
#define RADIO_PACKET_TYPE_LORA                0x01U

#define RADIO_STDBY_RC                        0x00U
#define RADIO_STDBY_XOSC                      0x01U

#define RADIO_SLEEP_COLD_START                0x00U
#define RADIO_SLEEP_WARM_START                0x04U

#define RADIO_REGULATOR_LDO                   0x00U
#define RADIO_REGULATOR_DCDC                  0x01U

#define RADIO_FALLBACK_STDBY_RC               0x20U
#define RADIO_FALLBACK_STDBY_XOSC             0x30U
#define RADIO_FALLBACK_FS                     0x40U

#define RADIO_RX_SINGLE_NO_TIMEOUT            0x000000U
#define RADIO_RX_CONTINUOUS                   0xFFFFFFU

/* Calibration bitmask */
#define RADIO_CAL_ALL                         0x7FU

/* Image calibration band pairs */
#define RADIO_CAL_IMG_430_440_MHZ_1           0x6BU
#define RADIO_CAL_IMG_430_440_MHZ_2           0x6FU
#define RADIO_CAL_IMG_470_510_MHZ_1           0x75U
#define RADIO_CAL_IMG_470_510_MHZ_2           0x81U
#define RADIO_CAL_IMG_779_787_MHZ_1           0xC1U
#define RADIO_CAL_IMG_779_787_MHZ_2           0xC5U
#define RADIO_CAL_IMG_863_870_MHZ_1           0xD7U
#define RADIO_CAL_IMG_863_870_MHZ_2           0xDBU
#define RADIO_CAL_IMG_902_928_MHZ_1           0xE1U
#define RADIO_CAL_IMG_902_928_MHZ_2           0xE9U

/* PA Ramp times */
#define RADIO_PA_RAMP_10U                     0x00U
#define RADIO_PA_RAMP_20U                     0x01U
#define RADIO_PA_RAMP_40U                     0x02U
#define RADIO_PA_RAMP_80U                     0x03U
#define RADIO_PA_RAMP_200U                    0x04U
#define RADIO_PA_RAMP_800U                    0x05U
#define RADIO_PA_RAMP_1700U                   0x06U
#define RADIO_PA_RAMP_3400U                   0x07U

/* LoRa Bandwidth */
#define RADIO_LORA_BW_7_8                     0x00U
#define RADIO_LORA_BW_10_4                    0x08U
#define RADIO_LORA_BW_15_6                    0x01U
#define RADIO_LORA_BW_20_8                    0x09U
#define RADIO_LORA_BW_31_25                   0x02U
#define RADIO_LORA_BW_41_7                    0x0AU
#define RADIO_LORA_BW_62_5                    0x03U
#define RADIO_LORA_BW_125                     0x04U
#define RADIO_LORA_BW_250                     0x05U
#define RADIO_LORA_BW_500                     0x06U

/* LoRa Coding Rate */
#define RADIO_LORA_CR_4_5                     0x01U
#define RADIO_LORA_CR_4_6                     0x02U
#define RADIO_LORA_CR_4_7                     0x03U
#define RADIO_LORA_CR_4_8                     0x04U

/* LoRa Packet Header / CRC / IQ */
#define RADIO_LORA_HEADER_EXPLICIT            0x00U
#define RADIO_LORA_HEADER_IMPLICIT            0x01U
#define RADIO_LORA_CRC_OFF                    0x00U
#define RADIO_LORA_CRC_ON                     0x01U
#define RADIO_LORA_IQ_STANDARD                0x00U
#define RADIO_LORA_IQ_INVERTED                0x01U

/* CAD */
#define RADIO_CAD_ON_1_SYMB                   0x00U
#define RADIO_CAD_ON_2_SYMB                   0x01U
#define RADIO_CAD_ON_4_SYMB                   0x02U
#define RADIO_CAD_ON_8_SYMB                   0x03U
#define RADIO_CAD_ON_16_SYMB                  0x04U
#define RADIO_CAD_EXIT_STDBY                  0x00U
#define RADIO_CAD_EXIT_RX                     0x01U

/* IRQ Bitmasks */
#define RADIO_IRQ_NONE                        0x0000U
#define RADIO_IRQ_TX_DONE                     (1U << 0)
#define RADIO_IRQ_RX_DONE                     (1U << 1)
#define RADIO_IRQ_PREAMBLE_DETECTED           (1U << 2)
#define RADIO_IRQ_SYNC_WORD_VALID             (1U << 3)
#define RADIO_IRQ_HEADER_VALID                (1U << 4)
#define RADIO_IRQ_HEADER_ERR                  (1U << 5)
#define RADIO_IRQ_CRC_ERR                     (1U << 6)
#define RADIO_IRQ_CAD_DONE                    (1U << 7)
#define RADIO_IRQ_CAD_DETECTED                (1U << 8)
#define RADIO_IRQ_TIMEOUT                     (1U << 9)
#define RADIO_IRQ_ALL                         0x03FFU

/* Device Error Bitmasks */
#define RADIO_ERR_RC64K_CALIB                 (1U << 0)
#define RADIO_ERR_RC13M_CALIB                 (1U << 1)
#define RADIO_ERR_PLL_CALIB                   (1U << 2)
#define RADIO_ERR_ADC_CALIB                   (1U << 3)
#define RADIO_ERR_IMG_CALIB                   (1U << 4)
#define RADIO_ERR_XOSC_START                  (1U << 5)
#define RADIO_ERR_PLL_LOCK                    (1U << 6)
#define RADIO_ERR_PA_RAMP                     (1U << 8)

/* Status Mode values (bits 6:4 of status byte) */
#define RADIO_MODE_STDBY_RC                   0x02U
#define RADIO_MODE_STDBY_XOSC                 0x03U
#define RADIO_MODE_FS                         0x04U
#define RADIO_MODE_RX                         0x05U
#define RADIO_MODE_TX                         0x06U

/* Command Status values (bits 3:1 of status byte) */
#define RADIO_CMD_STATUS_DATA_AVAILABLE       0x02U
#define RADIO_CMD_STATUS_TIMEOUT              0x03U
#define RADIO_CMD_STATUS_PROCESSING_ERR       0x04U
#define RADIO_CMD_STATUS_EXEC_FAIL            0x05U
#define RADIO_CMD_STATUS_TX_DONE              0x06U

/* ==========================================================================
 * Types
 * ========================================================================== */
typedef enum {
  RADIO_RF_SW_OFF = 0,
  RADIO_RF_SW_RX,
  RADIO_RF_SW_TX,
} radio_rf_sw_mode_t;

typedef struct {
  uint8_t raw;
  uint8_t status_mode;
  uint8_t cmd_status;
} radio_status_t;

typedef struct {
  uint8_t length;
  int16_t rssi_pkt_dbm;
  int8_t snr_pkt_db;
  int16_t signal_rssi_dbm;
} radio_rx_info_t;

typedef struct {
  uint32_t frequency_hz;
  int8_t tx_power_dbm;
  uint8_t pa_ramp_time;
  uint8_t spreading_factor;   /* 5..12 */
  uint8_t bandwidth;          /* RADIO_LORA_BW_* */
  uint8_t coding_rate;        /* RADIO_LORA_CR_* */
  uint8_t low_data_rate_opt;  /* 0 = off, 1 = on, 0xFF = auto */
  uint16_t preamble_len;
  uint8_t header_type;        /* RADIO_LORA_HEADER_* */
  uint8_t crc_on;             /* RADIO_LORA_CRC_* */
  uint8_t invert_iq;          /* RADIO_LORA_IQ_* */
  uint16_t sync_word;         /* RADIO_SYNC_WORD_PRIVATE or _PUBLIC */
  bool rx_boosted;
} radio_lora_config_t;

/* Default LoRa configuration matching T1100 / Wio-E5 */
void radio_default_lora_config(radio_lora_config_t *cfg);

/* Initialization & Hardware Control */
radio_err_t radio_init(const radio_lora_config_t *cfg);
void radio_set_rf_switch(radio_rf_sw_mode_t mode);

/* Mode Control */
radio_err_t radio_set_sleep(bool warm_start);
radio_err_t radio_set_standby(uint8_t mode);
radio_err_t radio_set_fs(void);
radio_err_t radio_calibrate(uint8_t calib_mask);
radio_err_t radio_calibrate_image(uint32_t freq_hz);
radio_err_t radio_set_rx_tx_fallback_mode(uint8_t mode);

/* Configuration */
radio_err_t radio_set_frequency(uint32_t freq_hz);
radio_err_t radio_set_tx_power(int8_t power_dbm, uint8_t ramp_time);
radio_err_t radio_set_lora_modulation(uint8_t sf, uint8_t bw, uint8_t cr,
                                      uint8_t ldro);
radio_err_t radio_set_lora_packet_params(uint16_t preamble_len,
                                         uint8_t header_type,
                                         uint8_t payload_len, uint8_t crc_on,
                                         uint8_t invert_iq);
radio_err_t radio_set_sync_word(uint16_t sync_word);
radio_err_t radio_set_rx_boosted(bool enable);
radio_err_t radio_set_buffer_base_addr(uint8_t tx_base, uint8_t rx_base);
radio_err_t radio_set_dio_irq_params(uint16_t irq_mask, uint16_t dio1_mask,
                                     uint16_t dio2_mask, uint16_t dio3_mask);
radio_err_t radio_set_cad_params(uint8_t symb_num, uint8_t det_peak,
                                 uint8_t det_min, uint8_t exit_mode,
                                 uint32_t timeout_ms);

/* TX / RX / CAD */
radio_err_t radio_transmit(const uint8_t *data, uint8_t len,
                           uint32_t timeout_ms);
radio_err_t radio_transmit_blocking(const uint8_t *data, uint8_t len,
                                    uint32_t timeout_ms);
radio_err_t radio_start_rx(uint32_t timeout_ms);
radio_err_t radio_read_rx_packet(uint8_t *buf, uint8_t max_len,
                                 radio_rx_info_t *info);
radio_err_t radio_start_cad(void);
radio_err_t radio_set_tx_continuous_wave(void);

/* Status, IRQs, Errors */
radio_err_t radio_get_status(radio_status_t *out);
radio_err_t radio_get_irq_status(uint16_t *irq_flags);
radio_err_t radio_clear_irq(uint16_t irq_mask);
radio_err_t radio_get_device_errors(uint16_t *errors);
radio_err_t radio_clear_device_errors(void);
radio_err_t radio_get_rssi_inst(int16_t *rssi_dbm);
radio_err_t radio_get_packet_status(radio_rx_info_t *info);

/* ==========================================================================
 * Interrupt-Driven IRQ Support (deferred processing)
 *
 * The STM32WL radio core routes its IRQ output to EXTI line 44 (RM0461),
 * delivered on SUBGHZ_Radio_IRQn. The ISR only acknowledges the EXTI line
 * and sets a volatile flag; all radio SPI traffic (GET_IRQ_STATUS /
 * CLEAR_IRQ_STATUS) happens in radio_process_irq(), which must be called
 * regularly from the main loop (thread context). This keeps the ISR short
 * and avoids SUBGHZSPI re-entrancy between the ISR and the polling APIs
 * used by the main loop.
 * ========================================================================== */
typedef void (*radio_irq_callback_t)(uint16_t irq_flags);

/* Enable SUBGHZ_Radio_IRQn: EXTI line 44 rising-edge interrupt at the given
 * pre-emption priority (works with NVIC_PRIORITYGROUP_4; SysTick uses 15 in
 * this project, so a value below 15 lets the radio preempt the tick). */
void radio_enable_irq(uint32_t preempt_priority);

/* Mask EXTI line 44 and disable SUBGHZ_Radio_IRQn in the NVIC. */
void radio_disable_irq(void);

/* Register (or clear, with cb = NULL) the callback invoked by
 * radio_process_irq() with the radio IRQ flags read from the radio. */
void radio_set_irq_callback(radio_irq_callback_t cb);

/* True when the ISR flagged a radio IRQ that radio_process_irq() has not
 * handled yet. */
bool radio_has_pending_irq(void);

/* Handle one pending radio IRQ: read and clear the radio IRQ status over
 * SPI, return the RF switch to OFF on terminal TX events (and on RX_DONE
 * once the radio leaves RX), accumulate the flags into the pending-flags
 * register, and invoke the registered callback. Safe to call
 * unconditionally; returns RADIO_OK when nothing is pending. */
radio_err_t radio_process_irq(void);

/* Read and clear the accumulated radio IRQ flags (OR of all flags seen
 * since the previous call). */
uint16_t radio_take_pending_irq(void);

/* Vector handler for SUBGHZ_Radio_IRQn (EXTI line 44). */
void SUBGHZ_Radio_IRQHandler(void);

/* Low-level Register & Buffer Access */
radio_err_t radio_write_reg(uint16_t addr, const uint8_t *data, uint8_t len);
radio_err_t radio_read_reg(uint16_t addr, uint8_t *data, uint8_t len);
radio_err_t radio_write_buffer(uint8_t offset, const uint8_t *data,
                               uint8_t len);
radio_err_t radio_read_buffer(uint8_t offset, uint8_t *data, uint8_t len);

/* Human-readable Status Helpers */
const char *radio_status_mode_str(uint8_t mode);
const char *radio_cmd_status_str(uint8_t cmd_status);

#endif /* RADIO_H */
