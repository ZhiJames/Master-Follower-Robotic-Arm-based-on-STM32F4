#ifndef STS3215_H
#define STS3215_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

//STS3215 Instruction
#define STS3215_PING                    0x01
#define STS3215_READ                    0x02
#define STS3215_WRITE                   0x03

//EEPROM registers
#define STS3215_REG_ID                  0x05
#define STS3215_REG_MAX_TORQUE          0x10

//SRAM control registers
#define STS3215_REG_TORQUE_EN           0x28
#define STS3215_REG_ACCELERATION        0x29
#define STS3215_REG_GOAL_POSITION       0x2A
#define STS3215_REG_GOAL_SPEED          0x2E
#define STS3215_REG_TORQUE_LIMIT        0x30

//Feedback registers
#define STS3215_REG_LOCK                0x37
#define STS3215_REG_PRESENT_POSITION    0x38
#define STS3215_REG_PRESENT_SPEED       0x3A
#define STS3215_REG_PRESENT_LOAD        0x3C
#define STS3215_REG_PRESENT_VOLTAGE     0x3E
#define STS3215_REG_PRESENT_TEMP        0x3F
#define STS3215_REG_PRESENT_CURRENT     0x45


extern UART_HandleTypeDef uart1;

bool STS3215_Ping(uint8_t id_byte);

//Read the Servo Current Position
bool STS3215_ReadPosition(uint8_t id, uint16_t *position);

//Set the Servo Torque
bool STS3215_SetTorque(uint8_t id, bool set_enable);

//Read Torque
bool STS3215_ReadTorque(uint8_t id, bool enabled);

//Set Servo Position
bool STS3215_SetPosition(uint8_t id, uint16_t position);

//Set servo id
bool STS3215_SetID(uint8_t current, uint8_t new_id);

#endif
