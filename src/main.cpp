#include "stm32f4xx_hal.h"
#include "config_board.hpp"
#include "config_app.hpp"
#include <cstdio>

#include "dl/gpio.hpp"
#include "dl/timer.hpp"
#include "dl/adc.hpp"
#include "dl/encoder_drv.hpp"
#include "dl/pwm.hpp"

#include "cl/button.hpp"
#include "cl/encoder.hpp"
#include "cl/servo.hpp"
#include "cl/light_sensor.hpp"
#include "cl/potentiometer.hpp"
#include "cl/motor.hpp"
#include "cl/led.hpp"

#include "bl/headlights.hpp"
#include "bl/engine.hpp"
#include "bl/mirror.hpp"

// Драйвери DL
Gpio gpio;
Timer timer;
Adc adc;
EncoderDrv encoder_drv;
Pwm pwm;

// Компоненти CL
Button button_light(gpio, timer, BUTTON1_LIGHT_PIN, TIM_CHANNEL_1);
Button button_motor(gpio, timer, BUTTON2_MOTOR_PIN, TIM_CHANNEL_2);
Button button_mirror(gpio, timer, BUTTON3_ENCODER_PIN, TIM_CHANNEL_3);

Encoder encoder(encoder_drv);
Servo servo(pwm);
LightSensor light_sensor(adc);
Potentiometer potentiometer(adc);
Motor motor(pwm, timer);
Led led(gpio);

// Компоненти BL
Headlights headlights(light_sensor, led);
Engine engine(potentiometer, motor);
Mirror mirror(encoder, servo);

// Прапорці подій від переривань
constexpr uint8_t EVENT_ADC =           0b00000001;
constexpr uint8_t EVENT_ENCODER =       0b00000010;
constexpr uint8_t EVENT_LIGHT_BUTTON =  0b00000100;
constexpr uint8_t EVENT_MOTOR_BUTTON =  0b00001000;
constexpr uint8_t EVENT_MIRROR_BUTTON = 0b00010000;

volatile uint8_t pending_events = 0U;

// UART
UART_HandleTypeDef uart = {};
char uart_buffer[80] = {};
uint32_t last_uart_report_us = 0U;

bool UART_Init()
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef gpio_uart = {0};
    gpio_uart.Pin = UART_TX_PIN;
    gpio_uart.Mode = GPIO_MODE_AF_PP;
    gpio_uart.Pull = GPIO_NOPULL;
    gpio_uart.Speed = GPIO_SPEED_FREQ_LOW;
    gpio_uart.Alternate = UART_TX_AF;

    HAL_GPIO_Init(UART_TX_PORT, &gpio_uart);

    uart.Instance = UART_INSTANCE;
    uart.Init.BaudRate = 115200;
    uart.Init.WordLength = UART_WORDLENGTH_8B;
    uart.Init.StopBits = UART_STOPBITS_1;
    uart.Init.Parity = UART_PARITY_NONE;
    uart.Init.Mode = UART_MODE_TX;
    uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    uart.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&uart) != HAL_OK)
        return false;

    HAL_NVIC_SetPriority(USART2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);

    return true;
}

// Періодична діагностика UART
void reportUart()
{
    uint32_t now = timer.nowUs();

    if (now - last_uart_report_us < UART_REPORT_PERIOD_US)
        return;

    if (HAL_UART_GetState(&uart) != HAL_UART_STATE_READY)
        return;

    uint16_t duty = potentiometer.filteredRaw() * 1000U / ADC_MAX;

    int length = std::snprintf(
        uart_buffer,
        sizeof(uart_buffer),
        "Light: %u | PWM: %u.%u%% | Servo: %ld deg | B1: %s | B2: %s | B3: %s\r\n",
        static_cast<unsigned>(light_sensor.filteredRaw()),
        static_cast<unsigned>(duty / 10U),
        static_cast<unsigned>(duty % 10U),
        static_cast<long>(servo.angle()),
        headlights.enabled() ? "ON" : "OFF",
        engine.enabled() ? "ON" : "OFF",
        mirror.enabled() ? "ON" : "OFF");

    if (length < 0 || length >= static_cast<int>(sizeof(uart_buffer)))
        return;
    

    if (HAL_UART_Transmit_IT(&uart,
                             reinterpret_cast<uint8_t *>(uart_buffer),
                             static_cast<uint16_t>(length)) == HAL_OK)
    {
        last_uart_report_us = now;
    }
}

// Обробка завершеного короткого натискання
void handleButtonEvent(Button &button, Button::InputEvent event,
                       uint8_t event_flag)
{
    if (button.onEvent(event) == Button::ButtonEvent::ShortPress)
    {
        pending_events |= event_flag;
    }
}

int main()
{
    HAL_Init();
    gpio.init();

    if (!UART_Init() ||
        !timer.init() ||
        !pwm.init() ||
        !adc.init() ||
        !encoder_drv.init())
    {
        while (1)
        {
        }
    }

    while (1)
    {
        // Отримання накопичених подій
        __disable_irq();
        uint8_t events = pending_events;
        pending_events = 0U;
        __enable_irq();

        // Нові дані ADC
        if (events & EVENT_ADC)
        {
            headlights.onSample();
            engine.onSample();
        }

        // Нові відліки енкодера
        if (events & EVENT_ENCODER)
            mirror.onEncoderEdge();

        // Завершені короткі натискання кнопок
        if (events & EVENT_LIGHT_BUTTON)
            headlights.toggle();

        if (events & EVENT_MOTOR_BUTTON)
            engine.toggle();

        if (events & EVENT_MIRROR_BUTTON)
            mirror.toggle();

        // Періодична діагностика UART
        reportUart();

        // Очікування наступного переривання
        __WFI();
    }
}

// Системний таймер HAL
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
}

// Переривання кнопок
extern "C" void EXTI3_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BUTTON1_LIGHT_PIN);
}

extern "C" void EXTI4_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BUTTON2_MOTOR_PIN);
}

extern "C" void EXTI9_5_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BUTTON3_ENCODER_PIN);
}

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == BUTTON1_LIGHT_PIN)
        handleButtonEvent(button_light, Button::InputEvent::Edge, EVENT_LIGHT_BUTTON);

    else if (pin == BUTTON2_MOTOR_PIN)
        handleButtonEvent(button_motor, Button::InputEvent::Edge, EVENT_MOTOR_BUTTON);

    else if (pin == BUTTON3_ENCODER_PIN)
        handleButtonEvent(button_mirror, Button::InputEvent::Edge, EVENT_MIRROR_BUTTON);
}

// Переривання TIM5
extern "C" void TIM5_IRQHandler(void)
{
    timer.handleIrq();
}

extern "C" void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIMEBASE_TIMER)
        return;

    switch (htim->Channel)
    {
    case HAL_TIM_ACTIVE_CHANNEL_1:
        handleButtonEvent(button_light, Button::InputEvent::TimerElapsed, EVENT_LIGHT_BUTTON);
        break;

    case HAL_TIM_ACTIVE_CHANNEL_2:
        handleButtonEvent(button_motor, Button::InputEvent::TimerElapsed, EVENT_MOTOR_BUTTON);
        break;

    case HAL_TIM_ACTIVE_CHANNEL_3:
        handleButtonEvent(button_mirror, Button::InputEvent::TimerElapsed, EVENT_MIRROR_BUTTON);
        break;
    }
}

// Переривання TIM3 — енкодер
extern "C" void TIM3_IRQHandler(void)
{
    encoder_drv.handleIrq();
}

extern "C" void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == ENCODER_TIMER)
        pending_events |= EVENT_ENCODER;
}

// Переривання DMA2 Stream0 — ADC1
extern "C" void DMA2_Stream0_IRQHandler(void)
{
    adc.handleDmaIrq();
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        pending_events |= EVENT_ADC;
}

// Переривання UART
extern "C" void USART2_IRQHandler(void)
{
    HAL_UART_IRQHandler(&uart);
}
