#include "tca9548a.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>
#include "peripheral_init.h"


HAL_StatusTypeDef TCA9548A_SelectChn(uint8_t channel){
    if(channel > 7){
        return HAL_ERROR;
    }

    uint8_t data = 1u << channel;

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(
        &i2c1, 
        TCA9584_ADDR, 
        &data, 
        sizeof(data), 
        100);
    
    return status;
}

HAL_StatusTypeDef TCA9548A_DisableAll(void){
    uint8_t data = 0x00;
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(
        &i2c1, 
        TCA9584_ADDR, 
        &data, 
        sizeof(data), 
        100);
    
    return status;                                                 
}

HAL_StatusTypeDef TCA9548A_SelectedChn(uint8_t *data){
    if(data == NULL){
        return HAL_ERROR;
    }

    HAL_StatusTypeDef status = HAL_I2C_Master_Receive(
        &i2c1, 
        TCA9584_ADDR, 
        data, 
        sizeof(*data), 
        100);

    return status;
}

HAL_StatusTypeDef TCA9548A_Init(void){
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(
        &i2c1, 
        TCA9584_ADDR, 
        3, 
        100);
    
    if(status != HAL_OK){
        return status;
    }

    return TCA9548A_DisableAll();
}
