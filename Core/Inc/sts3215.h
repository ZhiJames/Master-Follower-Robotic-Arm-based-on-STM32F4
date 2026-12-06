#ifndef STS3215_H
#define STS3215_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

extern UART_HandleTypeDef uart1;

bool STS3215_Ping(uint8_t id_byte);

#endif
