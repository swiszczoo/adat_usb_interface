#pragma once
#include "../common/num_types.hpp"

#include <stm32f4xx.h>

template <u32 basePriMax = 0x10>
class CriticalSection {
public:
    __attribute__((always_inline)) CriticalSection()
        : m_prevBasePri(__get_BASEPRI())
    {
        __ISB();
    }

    __attribute__((always_inline)) ~CriticalSection()
    {
        __set_BASEPRI(m_prevBasePri);
        __ISB();
    }

    CriticalSection(const CriticalSection&) = delete;
    CriticalSection(CriticalSection&&) = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;
    CriticalSection& operator=(CriticalSection&&) = delete;

private:
    u32 m_prevBasePri;
};
