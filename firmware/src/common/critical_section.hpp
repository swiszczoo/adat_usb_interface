#pragma once
#include <stm32f4xx.h>

class CriticalSection {
public:
    CriticalSection()
    {
        __disable_irq();
    }

    ~CriticalSection()
    {
        __enable_irq();
    }

    CriticalSection(const CriticalSection&) = delete;
    CriticalSection(CriticalSection&&) = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;
    CriticalSection& operator=(CriticalSection&&) = delete;
};
