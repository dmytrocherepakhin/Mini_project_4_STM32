#include "services/logger.hpp"
#include <cstdio>

Logger::Logger(Uart &uart, FsmTrace &trace)
    : uart_(uart), trace_(trace)
{
}

// Збереження даних періодичної діагностики
void Logger::reportPeriodic(const PeriodicData &data)
{
    if (!LOG_PERIODIC_ENABLED)
        return;

    periodic_ = data;
    periodic_pending_ = true;
}

// Перевірка довжини сформованого рядка
void Logger::setLength(int length)
{
    length_ = (length > 0 &&
               length < static_cast<int>(sizeof(buffer_)))
                  ? static_cast<uint16_t>(length)
                  : 0U;
}

// Формування періодичного рядка
void Logger::formatPeriodic()
{
    setLength(std::snprintf(
        buffer_,
        sizeof(buffer_),
        "Light: %u | PWM: %u.%u%% | Servo: %ld deg | VREF: %u | VDDA: %lu mV | B1: %s | B2: %s | B3: %s\r\n",
        static_cast<unsigned>(periodic_.light),
        static_cast<unsigned>(periodic_.pwm_permil / 10U),
        static_cast<unsigned>(periodic_.pwm_permil % 10U),
        static_cast<long>(periodic_.servo),
        static_cast<unsigned>(periodic_.vref),
        static_cast<unsigned long>(periodic_.vdda),
        periodic_.b1 ? "ON" : "OFF",
        periodic_.b2 ? "ON" : "OFF",
        periodic_.b3 ? "ON" : "OFF"));
}

// Формування рядка події FSM
void Logger::formatEvent(const FsmTrace::Record &record)
{
    char timestamp[32] = "RTC INVALID";

    if (record.time_valid)
    {
        const Rtc::Time &t = record.time;

        std::snprintf(
            timestamp,
            sizeof(timestamp),
            "%02u.%02u.%04u %02u:%02u:%02u",
            static_cast<unsigned>(t.day),
            static_cast<unsigned>(t.month),
            static_cast<unsigned>(t.year),
            static_cast<unsigned>(t.hour),
            static_cast<unsigned>(t.minute),
            static_cast<unsigned>(t.second));
    }

    setLength(std::snprintf(
        buffer_,
        sizeof(buffer_),
        "-------------------------------------------- %s | %s | %s | %s -> %s\r\n",
        timestamp,
        record.component,
        record.event,
        record.from,
        record.to));
}

// Обробка черги та запуск DMA
void Logger::process()
{
    if (!uart_.ready())
        return;

    if (length_ == 0U)
    {
        FsmTrace::Record record{};

        if (trace_.pop(record))
        {
            formatEvent(record);
        }
        else if (uint32_t dropped = trace_.takeDropped())
        {
            setLength(std::snprintf(
                buffer_,
                sizeof(buffer_),
                "-------------------------------------------- LOST FSM EVENTS: %lu\r\n",
                static_cast<unsigned long>(dropped)));
        }
        else if (periodic_pending_)
        {
            formatPeriodic();
            periodic_pending_ = false;
        }
    }

    if (length_ != 0U)
    {
        if (uart_.send(
                reinterpret_cast<uint8_t *>(buffer_),
                length_) == HAL_OK)
        {
            length_ = 0U;
        }
    }
}
