#pragma once
#include "stm32f4xx_hal.h"

class Uart
{
public:
    bool init();

    HAL_StatusTypeDef send(uint8_t *data, uint16_t size);

    bool ready();
    uint32_t lastError();

    void handleIrq();
    void handleDmaIrq();

    bool owns(const UART_HandleTypeDef *huart) const;

private:
    UART_HandleTypeDef handle_{};
    DMA_HandleTypeDef dma_{};
};
