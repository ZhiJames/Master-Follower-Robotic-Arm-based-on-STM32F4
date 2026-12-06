#include "sts3215.h"
#include "peripheral_init.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_uart.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
    Verify STM32 can communicate with STS3215 servo
*/
bool STS3215_Ping(uint8_t id_byte){
    //request packet
    //packet format: Header Header ServoID Length PING CheckSum 
    uint8_t request_packet[] = {0xFF, 0xFF, id_byte, 0x02, 0x01, 0x00};
    uint8_t reply_packet[6];

    //calculate checksum
    request_packet[5] = (uint8_t)~(request_packet[2] + request_packet[3] + request_packet[4]);

    if(HAL_HalfDuplex_EnableTransmitter(&uart1) != HAL_OK){
        printf("Servo UART could not enter transmit mode\r\n");
        return false;
    }

    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(&uart1, request_packet, sizeof(request_packet), 10);
    HAL_StatusTypeDef rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    if(tx_status != HAL_OK || rx_mode_status != HAL_OK){
        printf("Servo UART transmit status %d, receive mode status %d\r\n",
               (int)tx_status, (int)rx_mode_status);
        return false;
    }

    HAL_StatusTypeDef rx_status = HAL_UART_Receive(&uart1, reply_packet, sizeof(reply_packet), 20);
    if(rx_status != HAL_OK){
        printf("Servo UART %s after %u of %u reply bytes (HAL status %d)\r\n",
               rx_status == HAL_TIMEOUT ? "timed out" : "receive failed",
               (unsigned)(sizeof(reply_packet) - uart1.RxXferCount),
               (unsigned)sizeof(reply_packet), (int)rx_status);
        return false;
    }

    uint8_t checksum = (uint8_t)~(reply_packet[2] + reply_packet[3] + reply_packet[4]);

    HAL_StatusTypeDef tx_status;
    HAL_StatusTypeDef rx_mode_status;
    HAL_StatusTypeDef rx_status;

    HAL_HalfDuplex_EnableTransmitter(&uart1);

    tx_status = HAL_UART_Transmit(
        &uart1,
        request_packet,
        sizeof(request_packet),
        10
    );

    rx_mode_status = HAL_HalfDuplex_EnableReceiver(&uart1);

    rx_status = HAL_UART_Receive(
        &uart1,
        reply_packet,
        sizeof(reply_packet),
        20
    );

    printf("TX status: %d\r\n", tx_status);
    printf("RX mode status: %d\r\n", rx_mode_status);
    printf("RX status: %d\r\n", rx_status);

    printf("TE: %d, RE: %d\r\n",
        !!(USART1->CR1 & USART_CR1_TE),
        !!(USART1->CR1 & USART_CR1_RE));

    printf("Received bytes: %u\r\n",
        (unsigned)(sizeof(reply_packet) -
                uart1.RxXferCount));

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


