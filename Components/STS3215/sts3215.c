#include "sts3215.h"
#include "peripheral_init.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_uart.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
    Checksum Calculation Helper Function
    Parameters: 1 - request command
                2 - size of the request packet
*/
static uint8_t Calculate_Checksum(uint8_t *request_packet, size_t packet_size){
    uint8_t checksum = 0;
    for(size_t i = 2; i + 1 < packet_size; i++){
        checksum += request_packet[i];
    } 
    return (uint8_t)~checksum;
}

/*
*   Register writing helper function
*/
static bool write_byte(uint8_t id, uint8_t addr, uint8_t value){
    uint8_t request_packet[8] = {
        0xFF,
        0xFF,
        id,
        0x04,
        STS3215_WRITE,
        addr,
        value,
        0x00
    };

    request_packet[7] = Calculate_Checksum(request_packet, sizeof(request_packet));

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        return false;
    }

    uint8_t reply_packet[6] = {0};
    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        return false;
    }

    uint8_t checksum = Calculate_Checksum(reply_packet, sizeof(reply_packet));
    if(reply_packet[0] != 0xFF ||
        reply_packet[1] != 0xFF ||
        reply_packet[2] != id ||
        reply_packet[3] != 0x02 ||
        reply_packet[4] != 0x00 ||
        reply_packet[5] != checksum){
            return false;
        }

    return true;
}

/*
    Verify STM32 can communicate with STS3215 servo
*/
bool STS3215_Ping(uint8_t id_byte){
    //request packet
    //packet format: Header Header ServoID Length PING CheckSum 
    uint8_t request_packet[6] = {0xFF, 0xFF, id_byte, 0x02, 0x01, 0x00};

    request_packet[5] = Calculate_Checksum(request_packet, sizeof(request_packet));

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        printf("Servo UART could not enter transmit mode\r\n");
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        printf("Servo UART transmit status %d, receive mode status %d\r\n", (int)tx_status, (int)rx_mode_status);
        return false;
    }

    uint8_t reply_packet[6] = {};
    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        return false;
    }

    uint8_t checksum = Calculate_Checksum(reply_packet, sizeof(reply_packet));

    bool valid_reply = (
            reply_packet[0] == 0xFF &&
            reply_packet[1] == 0xFF &&
            reply_packet[2] == id_byte &&
            reply_packet[3] == 0x02 &&
            reply_packet[5] == checksum);
    if(!valid_reply){
        printf("Servo reply rejected: %02X %02X %02X %02X %02X %02X\r\n",
               (unsigned)reply_packet[0], (unsigned)reply_packet[1],
               (unsigned)reply_packet[2], (unsigned)reply_packet[3],
               (unsigned)reply_packet[4], (unsigned)reply_packet[5]);
    }
    return valid_reply;
}

/*
    Read the current Servo position
    By accessing present position low and present position high registers
*/
bool STS3215_ReadPosition(uint8_t id, uint16_t *position){
    uint8_t request_packet[8] = {0xFF, 0xFF, id, 0x04, 0x02, 0x38, 0x02, 0x00};
    request_packet[7] = Calculate_Checksum(request_packet, sizeof(request_packet));

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        return false;
    }

    uint8_t reply_packet[8] = {0};
    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        return false;
    }

    uint8_t checksum = Calculate_Checksum(reply_packet, sizeof(reply_packet));
    if(reply_packet[0] != 0xFF ||
        reply_packet[1] != 0xFF ||
        reply_packet[2] != id ||
        reply_packet[3] != 0x04 ||
        reply_packet[4] != 0x00 ||
        reply_packet[7] != checksum){
            return false;
        }

    *position = (uint16_t)reply_packet[5] | ((uint16_t)reply_packet[6] << 8);

    return true;
}

bool STS3215_SetTorque(uint8_t id, bool set_enable){
    uint8_t request_packet[8] = {0xFF, 0xFF, id, 0x04, 0x03, 0x28, (set_enable ? 0x01 : 0x00), 0x00};
    request_packet[7] = Calculate_Checksum(request_packet, sizeof(request_packet));

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        return false;
    }

    uint8_t reply_packet[6] = {0};
    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        return false;
    }

    uint8_t checksum = Calculate_Checksum(reply_packet, sizeof(reply_packet));
    if(reply_packet[0] != 0xFF ||
        reply_packet[1] != 0xFF ||
        reply_packet[2] != id ||
        reply_packet[3] != 0x02 ||
        reply_packet[4] != 0x00 ||
        reply_packet[5] != checksum){
            return false;
        }

    return true;
}

bool STS3215_ReadTorque(uint8_t id, bool enabled){
    return write_byte(
        id, 
        STS3215_REG_TORQUE_EN, 
        enabled ? 0x01 : 0x00);
}

bool STS3215_SetPosition(uint8_t id, uint16_t position){
    uint8_t request_packet[9] = {0xFF, 0xFF, 
                                id, 0x05, STS3215_WRITE, 
                                STS3215_REG_GOAL_POSITION, (uint8_t)(position & 0xFF), 
                                (uint8_t)(position >> 8), 0x00};
    request_packet[8] = Calculate_Checksum(request_packet, sizeof(request_packet));

    if(position > 4095){
        return false;
    }

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        return false;
    }

    uint8_t reply_packet[6] = {0};
    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        return false;
    }

    uint8_t checksum = Calculate_Checksum(reply_packet, sizeof(reply_packet));
    if(reply_packet[0] != 0xFF ||
        reply_packet[1] != 0xFF ||
        reply_packet[2] != id ||
        reply_packet[3] != 0x02 ||
        reply_packet[4] != 0x00 ||
        reply_packet[5] != checksum){
            return false;
        }

    return true;
}

bool STS3215_SetID(uint8_t current, uint8_t new_id){
    //verify communication
    if(!STS3215_Ping(current)){
        return false;
    }
    if(current == new_id){
        return true;
    }

    if(!write_byte(current, STS3215_REG_LOCK, 0)){
        write_byte(current, STS3215_REG_LOCK, 1);
        return false;
    }

    //change id
    write_byte(current, STS3215_REG_ID, new_id);
    if(!STS3215_Ping(new_id)){
        write_byte(current, STS3215_REG_LOCK, 1);
        write_byte(new_id, STS3215_REG_LOCK, 1);
        return false;
    }

    if(!write_byte(current, STS3215_REG_LOCK, 1)){
        return false;
    }

    return true;
}



