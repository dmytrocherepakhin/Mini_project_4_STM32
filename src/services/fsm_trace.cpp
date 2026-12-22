#include "services/fsm_trace.hpp"

// Оновлення поточного часу RTC
void FsmTrace::setTime(const Rtc::Time &time, bool valid)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    time_ = time;
    time_valid_ = valid;

    __set_PRIMASK(primask);
}

// Додавання події до черги
bool FsmTrace::push(const char *component,
                    const char *event,
                    const char *from,
                    const char *to)
{
    if (!LOG_FSM_ENABLED)
        return false;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (count_ == FSM_TRACE_QUEUE_SIZE)
    {
        ++dropped_;
        __set_PRIMASK(primask);
        return false;
    }

    queue_[head_] = {
        time_,
        time_valid_,
        component,
        event,
        from,
        to
    };

    head_ = (head_ + 1U) % FSM_TRACE_QUEUE_SIZE;
    ++count_;

    __set_PRIMASK(primask);

    return true;
}

// Отримання найстарішої події
bool FsmTrace::pop(Record &record)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (count_ == 0U)
    {
        __set_PRIMASK(primask);
        return false;
    }

    record = queue_[tail_];

    tail_ = (tail_ + 1U) % FSM_TRACE_QUEUE_SIZE;
    --count_;

    __set_PRIMASK(primask);

    return true;
}

// Отримання кількості втрачених записів
uint32_t FsmTrace::takeDropped()
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint32_t result = dropped_;
    dropped_ = 0U;

    __set_PRIMASK(primask);

    return result;
}
