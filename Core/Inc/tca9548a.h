#ifndef TCA9548A_H
#define TCA9548A_H

#include "stm32f446xx.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>

#define TCA9584_ADDR                    (0x70 << 1)

HAL_StatusTypeDef TCA9548A_Init(void);
HAL_StatusTypeDef TCA9548A_SelectChn(uint8_t channel);
HAL_StatusTypeDef TCA9548A_DisableAll(void);
HAL_StatusTypeDef TCA9548A_SelectedChn(uint8_t *data);


#endif
