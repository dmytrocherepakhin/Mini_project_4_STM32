#include "dl/uart.hpp"
#include "config_board.hpp"

bool Uart::init()
{
    // Тактування
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    // Налаштування GPIO
    GPIO_InitTypeDef gpio = {};
    gpio.Pin = UART_TX_PIN;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = UART_TX_AF;

    HAL_GPIO_Init(UART_TX_PORT, &gpio);

    // Налаштування UART
    handle_.Instance = UART_INSTANCE;
    handle_.Init.BaudRate = UART_BAUD_RATE;
    handle_.Init.WordLength = UART_WORDLENGTH_8B;
    handle_.Init.StopBits = UART_STOPBITS_1;
    handle_.Init.Parity = UART_PARITY_NONE;
    handle_.Init.Mode = UART_MODE_TX;
    handle_.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    handle_.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&handle_) != HAL_OK)
        return false;

    // Налаштування DMA
    dma_.Instance = UART_TX_DMA_STREAM;
    dma_.Init.Channel = UART_TX_DMA_CHANNEL;
    dma_.Init.Direction = DMA_MEMORY_TO_PERIPH;
    dma_.Init.PeriphInc = DMA_PINC_DISABLE;
    dma_.Init.MemInc = DMA_MINC_ENABLE;
    dma_.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    dma_.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    dma_.Init.Mode = DMA_NORMAL;
    dma_.Init.Priority = DMA_PRIORITY_LOW;
    dma_.Init.FIFOMode = DMA_FIFOMODE_DISABLE;

    if (HAL_DMA_Init(&dma_) != HAL_OK)
        return false;

    // Зв'язування UART та DMA
    __HAL_LINKDMA(&handle_, hdmatx, dma_);

    // Переривання DMA
    HAL_NVIC_SetPriority(UART_TX_DMA_IRQ, 6, 0);
    HAL_NVIC_EnableIRQ(UART_TX_DMA_IRQ);

    // Переривання UART
    HAL_NVIC_SetPriority(UART_IRQ, 6, 0);
    HAL_NVIC_EnableIRQ(UART_IRQ);

    return true;
}

// Запуск асинхронної передачі
HAL_StatusTypeDef Uart::send(uint8_t *data, uint16_t size)
{
    return HAL_UART_Transmit_DMA(&handle_, data, size);
}

// Готовність до наступної передачі
bool Uart::ready()
{
    return HAL_UART_GetState(&handle_) == HAL_UART_STATE_READY;
}

// Код помилки HAL
uint32_t Uart::lastError()
{
    return HAL_UART_GetError(&handle_);
}

// Обробник переривання UART
void Uart::handleIrq()
{
    HAL_UART_IRQHandler(&handle_);
}

// Обробник переривання DMA
void Uart::handleDmaIrq()
{
    HAL_DMA_IRQHandler(&dma_);
}

// Перевірка належності callback до цього драйвера
bool Uart::owns(const UART_HandleTypeDef *huart) const
{
    return huart == &handle_;
}
