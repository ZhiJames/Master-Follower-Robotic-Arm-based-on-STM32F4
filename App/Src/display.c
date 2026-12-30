#include "display.h"
#include "ssd1306.h"
#include <stdint.h>
#include <stdio.h>

void Display_DrawAngle(uint8_t x, uint8_t y, uint16_t angle){
    char buffer[8];

    uint32_t degree = (uint32_t)angle * 3600u / 4096u;

    snprintf(buffer, sizeof(buffer), "%lu.%lu", (unsigned long)(degree / 10u), (unsigned long)(degree % 10u));

    SSD1306_DrawNum(x, y, buffer);
}


