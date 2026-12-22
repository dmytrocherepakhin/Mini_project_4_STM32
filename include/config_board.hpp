
#pragma once
#include "stm32f4xx_hal.h"

// Фоторезистор
#define LIGHT_PORT GPIOA
#define LIGHT_PIN GPIO_PIN_1
#define LIGHT_ADC_CHANNEL ADC_CHANNEL_1

// Головне світло
#define LED_PORT GPIOB
#define LED_PIN GPIO_PIN_12

// Енкодер
#define ENCODER_PORT GPIOA
#define ENCODER_A_PIN GPIO_PIN_6
#define ENCODER_B_PIN GPIO_PIN_7
#define ENCODER_TIMER TIM3
#define ENCODER_AF GPIO_AF2_TIM3

// Сервопривід
#define SERVO_PORT GPIOA
#define SERVO_PIN GPIO_PIN_8
#define SERVO_TIMER TIM1
#define SERVO_CHANNEL TIM_CHANNEL_1
#define SERVO_AF GPIO_AF1_TIM1
#define SERVO_POLARITY TIM_OCPOLARITY_LOW // Інверсія сигналу через транзистор

// Потенціометр
#define POT_PORT GPIOB
#define POT_PIN GPIO_PIN_1
#define POT_ADC_CHANNEL ADC_CHANNEL_9

// Двигун
#define MOTOR_PORT GPIOB
#define MOTOR_PIN GPIO_PIN_6
#define MOTOR_TIMER TIM4
#define MOTOR_CHANNEL TIM_CHANNEL_1
#define MOTOR_AF GPIO_AF2_TIM4

// Кнопки керування каналами
#define BUTTON_PORT GPIOA
#define BUTTON1_LIGHT_PIN GPIO_PIN_3
#define BUTTON2_MOTOR_PIN GPIO_PIN_4
#define BUTTON3_ENCODER_PIN GPIO_PIN_5

// UART
#define UART_TX_PORT GPIOA
#define UART_TX_PIN GPIO_PIN_2
#define UART_INSTANCE USART2
#define UART_TX_AF GPIO_AF7_USART2

// Службові таймери
#define ADC_TRIGGER_TIMER TIM2 // Таймер для запуску АЦП
#define TIMEBASE_TIMER TIM5    // Таймер часових подій для FSM кнопок

#define TIM_CLOCK_HZ 16000000U // Тактування таймерів: 16 МГц
#define TIMER_TICK_HZ 1000000U // Один такт лічильника: 1 мкс
#define SERVO_PWM_HZ 50U       // Частота керування сервоприводом
#define MOTOR_PWM_HZ 1000U     // Частота керування двигуном
#define ADC_SAMPLE_HZ 50U      // Частота вибірки аналогових сигналів

//------------------------------------------ new --------------------------------------------

// UART DMA
#define UART_BAUD_RATE 115200U
#define UART_TX_DMA_STREAM DMA1_Stream6
#define UART_TX_DMA_CHANNEL DMA_CHANNEL_4
#define UART_TX_DMA_IRQ DMA1_Stream6_IRQn
#define UART_IRQ USART2_IRQn

// I2C
#define I2C_INSTANCE I2C1
#define I2C_PORT GPIOB
#define I2C_SCL_PIN GPIO_PIN_8
#define I2C_SDA_PIN GPIO_PIN_9
#define I2C_AF GPIO_AF4_I2C1
#define I2C_CLOCK_HZ 100000U
#define I2C_EV_IRQ I2C1_EV_IRQn
#define I2C_ER_IRQ I2C1_ER_IRQn

// RTC DS1307
#define RTC_I2C_ADDRESS 0x68U

// Внутрішнє джерело опорної напруги ADC
#define ADC_VREFINT_CHANNEL ADC_CHANNEL_VREFINT
#define ADC_VREFINT_CAL_ADDR 0x1FFF7A2AU
#define ADC_VREFINT_CAL_VDDA_MV 3300U
#define ADC_VREFINT_SAMPLE_TIME ADC_SAMPLETIME_480CYCLES
