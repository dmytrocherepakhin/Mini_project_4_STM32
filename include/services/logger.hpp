#pragma once
#include "dl/uart.hpp"
#include "services/fsm_trace.hpp"
#include "config_app.hpp"

class Logger
{
public:
    struct PeriodicData
    {
        uint16_t light;
        uint16_t pwm_permil;
        int32_t servo;
        uint16_t vref;
        uint32_t vdda;
        bool b1;
        bool b2;
        bool b3;
    };

    Logger(Uart &uart, FsmTrace &trace);

    void reportPeriodic(const PeriodicData &data);
    void process();

private:
    Uart &uart_;
    FsmTrace &trace_;

    PeriodicData periodic_{};
    bool periodic_pending_ = false;

    char buffer_[UART_TX_BUFFER_SIZE]{};
    uint16_t length_ = 0U;

    void formatPeriodic();
    void formatEvent(const FsmTrace::Record &record);
    void setLength(int length);
};
