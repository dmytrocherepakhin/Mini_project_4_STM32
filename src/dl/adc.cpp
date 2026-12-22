#include "dl/adc.hpp"
#include "config_board.hpp"
#include "config_app.hpp"

bool Adc::init()
{
    // Дозвіл тактування периферії
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    // Налаштування аналогових входів
    GPIO_InitTypeDef gpio = {0};
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;

    gpio.Pin = LIGHT_PIN;
    HAL_GPIO_Init(LIGHT_PORT, &gpio);

    gpio.Pin = POT_PIN;
    HAL_GPIO_Init(POT_PORT, &gpio);

    // Налаштування DMA для ADC1
    handle_dma_.Instance = DMA2_Stream0;
    handle_dma_.Init.Channel = DMA_CHANNEL_0;
    handle_dma_.Init.Direction = DMA_PERIPH_TO_MEMORY;
    handle_dma_.Init.PeriphInc = DMA_PINC_DISABLE;
    handle_dma_.Init.MemInc = DMA_MINC_ENABLE;
    handle_dma_.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
    handle_dma_.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
    handle_dma_.Init.Mode = DMA_CIRCULAR;
    handle_dma_.Init.Priority = DMA_PRIORITY_LOW;
    handle_dma_.Init.FIFOMode = DMA_FIFOMODE_DISABLE;

    if (HAL_DMA_Init(&handle_dma_) != HAL_OK)
        return false;

    // Налаштування ADC1
    handle_adc_.Instance = ADC1;
    handle_adc_.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    handle_adc_.Init.Resolution = ADC_RESOLUTION_12B;
    handle_adc_.Init.ScanConvMode = ENABLE;
    handle_adc_.Init.ContinuousConvMode = DISABLE;
    handle_adc_.Init.DiscontinuousConvMode = DISABLE;
    handle_adc_.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
    handle_adc_.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO;
    handle_adc_.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    handle_adc_.Init.NbrOfConversion = 3;
    handle_adc_.Init.DMAContinuousRequests = ENABLE;
    handle_adc_.Init.EOCSelection = ADC_EOC_SEQ_CONV;

    __HAL_LINKDMA(&handle_adc_, DMA_Handle, handle_dma_);

    if (HAL_ADC_Init(&handle_adc_) != HAL_OK)
        return false;

    // Канал 1: фоторезистор
    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel = LIGHT_ADC_CHANNEL;
    ch.Rank = 1;
    ch.SamplingTime = ADC_SAMPLETIME_84CYCLES;

    if (HAL_ADC_ConfigChannel(&handle_adc_, &ch) != HAL_OK)
        return false;

    // Канал 2: потенціометр
    ch.Channel = POT_ADC_CHANNEL;
    ch.Rank = 2;

    if (HAL_ADC_ConfigChannel(&handle_adc_, &ch) != HAL_OK)
        return false;

    // Канал 3: внутрішня опорна напруга VREFINT
    ch.Channel = ADC_VREFINT_CHANNEL;
    ch.Rank = 3;
    ch.SamplingTime = ADC_VREFINT_SAMPLE_TIME;

    if (HAL_ADC_ConfigChannel(&handle_adc_, &ch) != HAL_OK)
        return false;

    // TIM2: частота запуску ADC — 50 Гц
    handle_adc_tim_.Instance = ADC_TRIGGER_TIMER;
    handle_adc_tim_.Init.Prescaler = TIM_CLOCK_HZ / TIMER_TICK_HZ - 1U;
    handle_adc_tim_.Init.CounterMode = TIM_COUNTERMODE_UP;
    handle_adc_tim_.Init.Period = TIMER_TICK_HZ / ADC_SAMPLE_HZ - 1U;
    handle_adc_tim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    handle_adc_tim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&handle_adc_tim_) != HAL_OK)
        return false;

    TIM_MasterConfigTypeDef master = {0};
    master.MasterOutputTrigger = TIM_TRGO_UPDATE;
    master.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;

    if (HAL_TIMEx_MasterConfigSynchronization(&handle_adc_tim_, &master) != HAL_OK)
        return false;

    // Дозвіл переривання DMA
    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

    // Запуск DMA та очікування апаратних запусків ADC
    if (HAL_ADC_Start_DMA(&handle_adc_, samples_, 3U) != HAL_OK)
        return false;

    // Повідомлення лише після заповнення всіх трьох елементів
    __HAL_DMA_DISABLE_IT(&handle_dma_, DMA_IT_HT);

    // Запуск TIM2
    if (HAL_TIM_Base_Start(&handle_adc_tim_) != HAL_OK)
    {
        HAL_ADC_Stop_DMA(&handle_adc_);
        return false;
    }

    return true;
}

void Adc::handleDmaIrq()
{
    HAL_DMA_IRQHandler(&handle_dma_);
}

uint16_t Adc::lightRaw() const
{
    const volatile uint32_t &value = samples_[0];
    return value;
}

uint16_t Adc::potRaw() const
{
    const volatile uint32_t &value = samples_[1];
    return value;
}

uint16_t Adc::vrefRaw() const
{
    const volatile uint32_t &value = samples_[2];
    return value;
}

// Розрахунок фактичної напруги VDDA, мВ
uint32_t Adc::vddaMv() const
{
    uint16_t raw = vrefRaw();

    if (raw == 0U)
        return 0U;

    uint16_t cal =
        *reinterpret_cast<const uint16_t *>(ADC_VREFINT_CAL_ADDR);

    return ADC_VREFINT_CAL_VDDA_MV * cal / raw;
}

// Перетворення коду АЦП у фактичну напругу, мВ
uint32_t Adc::rawToMv(uint16_t raw) const
{
    return static_cast<uint64_t>(raw) * vddaMv() / ADC_MAX;
}
