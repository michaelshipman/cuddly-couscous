#include "main.h"
#include "radio.h"
#include "stm32wlxx.h"
#include "system.h"
#include "usart.h"

#include <stdint.h>
#include <stdio.h>

static char log_buf[128];

static void log_str(char *buf, uint32_t len) {
  if (len == 0U) {
    return;
  }
  while (send_lpuart1_data(buf, len) < 0) {
  }
}

int main(void) {
  /* System interrupt init */
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn,
                   NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 15, 0));

  init_sys_clock();
  lpuart1_init();

  radio_lora_config_t radio_cfg;
  radio_default_lora_config(&radio_cfg);

  radio_err_t err = radio_init(&radio_cfg);
  int n = snprintf(log_buf, sizeof(log_buf), "radio_init: %d\r\n", (int)err);
  if (n > 0) {
    log_str(log_buf, (uint32_t)n);
  }

  if (err == RADIO_OK) {
    (void)radio_set_fs();
  }

  radio_status_t status = {0};
  uint16_t dev_err = 0U;

  while (1) {
    err = radio_get_status(&status);
    (void)radio_get_device_errors(&dev_err);

    if (err == RADIO_OK) {
      n = snprintf(log_buf, sizeof(log_buf),
                   "Mode: %s (%u), Cmd: %s (%u), Err: 0x%04X\r\n",
                   radio_status_mode_str(status.status_mode),
                   status.status_mode, radio_cmd_status_str(status.cmd_status),
                   status.cmd_status, dev_err);
    } else {
      n = snprintf(log_buf, sizeof(log_buf), "radio_get_status failed: %d\r\n",
                   (int)err);
    }

    if (n > 0) {
      log_str(log_buf, (uint32_t)n);
    }

    LL_mDelay(500U);
  }
}
