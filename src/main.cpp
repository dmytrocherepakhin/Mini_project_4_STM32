#include "stm32f4xx_hal.h"
#include "config_board.hpp"
#include "config_app.hpp"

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

//------------------------------ new -------------------------------
#include "dl/uart.hpp"
#include "dl/i2c.hpp"
#include "cl/rtc.hpp"
#include "services/fsm_trace.hpp"
#include "services/logger.hpp"

// Драйвери DL
Gpio gpio;
Timer timer;
Adc adc;
EncoderDrv encoder_drv;
Pwm pwm;
FsmTrace fsm_trace;

// Компоненти CL
Button button_light(gpio, timer, BUTTON1_LIGHT_PIN,
                    TIM_CHANNEL_1, fsm_trace, "BUTTON1");

Button button_motor(gpio, timer, BUTTON2_MOTOR_PIN,
                    TIM_CHANNEL_2, fsm_trace, "BUTTON2");

Button button_mirror(gpio, timer, BUTTON3_ENCODER_PIN,
                     TIM_CHANNEL_3, fsm_trace, "BUTTON3");

Encoder encoder(encoder_drv);
Servo servo(pwm);
LightSensor light_sensor(adc);
Potentiometer potentiometer(adc);
Motor motor(pwm, timer, fsm_trace);
Led led(gpio, fsm_trace);

// Компоненти BL
Headlights headlights(light_sensor, led);
Engine engine(potentiometer, motor);
Mirror mirror(encoder, servo);

//----------------------------- new ---------------------------------
// I2C та RTC
I2c i2c;
Rtc rtc(i2c);

HAL_StatusTypeDef rtc_status = HAL_ERROR;

// Прапорці подій від переривань
constexpr uint8_t EVENT_ADC = 0b00000001;
constexpr uint8_t EVENT_ENCODER = 0b00000010;
constexpr uint8_t EVENT_LIGHT_BUTTON = 0b00000100;
constexpr uint8_t EVENT_MOTOR_BUTTON = 0b00001000;
constexpr uint8_t EVENT_MIRROR_BUTTON = 0b00010000;

//----------------------------- new ---------------------------------
constexpr uint8_t EVENT_RTC_READ = 0b00100000;
constexpr uint8_t EVENT_I2C_DONE = 0b01000000;

volatile uint8_t pending_events = 0U;

//------------------------------- new ------------------------------
void postEvent(uint8_t event)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    pending_events |= event;
    __set_PRIMASK(primask);
}

// UART
Uart uart;
Logger logger(uart, fsm_trace);
uint32_t last_uart_report_us = 0U;

//------------------------------- new ------------------------------
// Періодична діагностика
void reportUart()
{
    uint32_t now = timer.nowUs();

    if (now - last_uart_report_us < UART_REPORT_PERIOD_US)
        return;

    uint16_t duty =
        potentiometer.filteredRaw() * 1000U / ADC_MAX;

    logger.reportPeriodic({light_sensor.filteredRaw(),
                           duty,
                           servo.angle(),
                           adc.vrefRaw(),
                           adc.vddaMv(),
                           headlights.enabled(),
                           engine.enabled(),
                           mirror.enabled()});

    last_uart_report_us = now;
}

// Обробка завершеного короткого натискання
void handleButtonEvent(Button &button,
                       Button::InputEvent event,
                       uint8_t event_flag)
{
    if (button.onEvent(event) == Button::ButtonEvent::ShortPress)
    {
        postEvent(event_flag);
    }
}

int main()
{
    HAL_Init();
    gpio.init();

    if (!uart.init() ||
        !timer.init() ||
        !pwm.init() ||
        !adc.init() ||
        !encoder_drv.init() ||
        !i2c.init())
    {
        while (1)
        {
        }
    }

    // Запуск першої транзакції RTC
    rtc_status = rtc.init();

    while (1)
    {
        // Отримання накопичених подій
        __disable_irq();
        uint8_t events = pending_events;
        pending_events = 0U;
        __enable_irq();

        //------------------------------- new -------------------------------
        // Завершення транзакції I2C
        if (events & EVENT_I2C_DONE)
        {
            rtc_status = rtc.onI2cComplete();
            fsm_trace.setTime(rtc.time(), rtc.valid());
        }

        // Періодичне зчитування RTC
        if (events & EVENT_RTC_READ)
            rtc_status = rtc.requestRead();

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

        // Обробка черги логування
        logger.process();

        // Очікування наступного переривання
        __WFI();
    }
}

// Системний таймер HAL
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();

    static uint32_t rtc_ticks = 0U;

    if (++rtc_ticks >= RTC_READ_PERIOD_US / 1000U)
    {
        rtc_ticks = 0U;
        postEvent(EVENT_RTC_READ);
    }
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

    case HAL_TIM_ACTIVE_CHANNEL_4:
    case HAL_TIM_ACTIVE_CHANNEL_CLEARED:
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
        postEvent(EVENT_ENCODER);
}

// Переривання DMA2 Stream0 — ADC1
extern "C" void DMA2_Stream0_IRQHandler(void)
{
    adc.handleDmaIrq();
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        postEvent(EVENT_ADC);
}

// Переривання UART
extern "C" void USART2_IRQHandler(void)
{
    uart.handleIrq();
}

//------------------------------- new -------------------------------
// Переривання DMA1 Stream6 — USART2 TX
extern "C" void DMA1_Stream6_IRQHandler(void)
{
    uart.handleDmaIrq();
}

// Переривання I2C
extern "C" void I2C1_EV_IRQHandler(void)
{
    i2c.handleEventIrq();
}

extern "C" void I2C1_ER_IRQHandler(void)
{
    i2c.handleErrorIrq();
}

// Завершення зчитування I2C
extern "C" void HAL_I2C_MemRxCpltCallback(
    I2C_HandleTypeDef *hi2c)
{
    if (i2c.onComplete(hi2c))
        postEvent(EVENT_I2C_DONE);
}

// Завершення запису I2C
extern "C" void HAL_I2C_MemTxCpltCallback(
    I2C_HandleTypeDef *hi2c)
{
    if (i2c.onComplete(hi2c))
        postEvent(EVENT_I2C_DONE);
}

// Помилка I2C
extern "C" void HAL_I2C_ErrorCallback(
    I2C_HandleTypeDef *hi2c)
{
    if (i2c.onError(hi2c))
        postEvent(EVENT_I2C_DONE);
}
