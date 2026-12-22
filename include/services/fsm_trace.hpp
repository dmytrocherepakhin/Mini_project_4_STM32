#pragma once
#include "cl/rtc.hpp"
#include "config_app.hpp"

class FsmTrace
{
public:
    struct Record
    {
        Rtc::Time time;
        bool time_valid;

        const char *component;
        const char *event;
        const char *from;
        const char *to;
    };

    void setTime(const Rtc::Time &time, bool valid);

    bool push(const char *component,
              const char *event,
              const char *from,
              const char *to);

    bool pop(Record &record);

    uint32_t takeDropped();

private:
    Rtc::Time time_{};
    bool time_valid_ = false;

    Record queue_[FSM_TRACE_QUEUE_SIZE]{};

    uint16_t head_ = 0U;
    uint16_t tail_ = 0U;
    uint16_t count_ = 0U;

    uint32_t dropped_ = 0U;
};
