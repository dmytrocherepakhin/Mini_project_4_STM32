#pragma once
#include <cstdint>

constexpr uint32_t LONG_PRESS_US = 2000000U; // 2 с
constexpr uint32_t DEBOUNCE_US = 50000U;
constexpr uint16_t ADC_MAX = 4095U;
constexpr uint8_t ANALOG_FILTER_DIVISOR = 8U;   // IIR-фільтр: 1/8 нового значення + 7/8 попереднього
constexpr uint16_t DARKNESS_ON_BELOW = 2800U;   // Гістерезис
constexpr uint16_t DAYLIGHT_OFF_ABOVE = 3000U;  // Гістерезис
constexpr uint16_t SPEED_CHANGE_PERMIL = 5U;    // Мінімальна зміна команди швидкості двигуна: 0,5%
constexpr int32_t ENCODER_COUNTS_PER_CLICK = 4; // Кількість відліків на один клік енкодера
constexpr int32_t SERVO_DEG_PER_CLICK = 5;      // Зміна кута серво на один клік енкодера
constexpr int32_t SERVO_START_ANGLE = 90;
constexpr int32_t SERVO_MAX_ANGLE = 180;
constexpr uint16_t SERVO_MIN_US = 500U;    // Тривалість імпульсу для кута 0°
constexpr uint16_t SERVO_MAX_US = 2400U;    // Тривалість імпульсу для кута 180°
constexpr uint16_t MOTOR_START_PERMIL = 1000U; // 100% — PWM для запуску
constexpr uint16_t MOTOR_MIN_PERMIL = 400U;   // 40% — мінімальний PWM для роботи
constexpr uint32_t MOTOR_START_US = 500000U;     // 500 мс — тривалість пускового режиму

//------------------------------- new -------------------------------

// Логування
constexpr bool LOG_PERIODIC_ENABLED = true;
constexpr bool LOG_FSM_ENABLED = true;
constexpr uint32_t UART_REPORT_PERIOD_US = 1000000U; // Період виведення UART — 1 с
constexpr uint16_t UART_TX_BUFFER_SIZE = 192U;
constexpr uint16_t FSM_TRACE_QUEUE_SIZE = 64U;

// RTC
constexpr bool RTC_SET_TIME_FROM_BUILD = false; // true = встановлювати час RTC з часу компіляції
constexpr uint32_t RTC_READ_PERIOD_US = 1000000U;
