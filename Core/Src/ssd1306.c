#include "ssd1306.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>
#include <string.h>

//define ssd1306 address
#define SSD1306_ADDR (0x3C << 1) //0x78
#define SSD1306_WIDTH 128u
#define SSD1306_HEIGHT 64u

static I2C_HandleTypeDef *oled_bus;
static uint8_t framebuffer[(SSD1306_WIDTH * SSD1306_HEIGHT) / 8u];


/*
    Initialize the SSD1306
    Start with blank
*/
HAL_StatusTypeDef SSD1306_Init(I2C_HandleTypeDef *i2c2){
    uint8_t ssd1306_commands[] = {0x00,             //I2C cojtr0l byte
                                0xAE,               //Keep display off during setup
                                0xD5, 0x80,     //Set the display clk
                                0xA8, 0x3F,     //Multiplex ratio: 64-1
                                0xD3, 0x00,     //No vertical offset
                                0x40,               //Start display at row 0
                                0x8D, 0x14,    //Enable the internal charge pump
                                0x20, 0x00,   //Use horizontal addressing for framebuffer writes
                                0xA1, 0xC8,   //Set the panel scan orientation
                                0xDA, 0x12,   //COM pin config
                                0x81, 0x7F,   //Set contrast
                                0xD9, 0xF1,   //Set the preCharge period
                                0xDB, 0x20,   //Set the VCOMH level
                                0x2E,              //Disable scrolling
                                0xA4, 0xA6,   //Show display RAM
                                0xAF               //Turn the display on
    };

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(i2c2, SSD1306_ADDR, ssd1306_commands, sizeof(ssd1306_commands), 50);

    if(status == HAL_OK){
        oled_bus = i2c2;
    }

    return status;

}

//clear
void SSD1306_Clear(void){
    memset(framebuffer, 0, sizeof(framebuffer));
}

//update
HAL_StatusTypeDef SSD1306_Update(void){
    if(oled_bus == NULL){
        return HAL_ERROR;
    }

    uint8_t window[] = {
        0x00,
        0x21, 0, (SSD1306_WIDTH - 1u),
        0x22, 0, (SSD1306_HEIGHT / 8u - 1u)
    };

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(oled_bus, SSD1306_ADDR, window, sizeof(window), 50);
    if(status != HAL_OK){
        return status;
    }

    uint8_t packet[SSD1306_WIDTH + 1u];
    packet[0] = 0x40; //tells oled the following are pixel data
    for(size_t offset = 0; offset < sizeof(framebuffer); offset += SSD1306_WIDTH){
        memcpy(&packet[1], &framebuffer[offset], SSD1306_WIDTH);
        status = HAL_I2C_Master_Transmit(oled_bus, SSD1306_ADDR, packet, sizeof(packet), 50);
        if(status != HAL_OK){
            return status;
        }
    }

    return HAL_OK;
}

void SSD1306_Draw(uint8_t x, uint8_t y){
    if(x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT){
        return;
    }

    size_t page = y / 8u;
    size_t index = page * SSD1306_WIDTH + x;
    uint8_t pixel_mask = (uint8_t)(1u << (y % 8u));
    framebuffer[index] |= pixel_mask;
}

