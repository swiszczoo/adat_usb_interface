#pragma once
#include "../common/num_types.hpp"

#include <stm32f4xx.h>

template <int Channel>
class Trace {
public:
    Trace()
    {
#ifndef NOTRACE
        ITM->LAR = 0xC5ACCE55UL;
        ITM->TCR = ITM_TCR_ITMENA_Msk | ITM_TCR_SWOENA_Msk;
        ITM->TER |= (1 << Channel);
#endif
    }

    void SendFloat(float value)
    {
#ifndef NOTRACE
        while (ITM->PORT[Channel].u32 == 0UL) { }
        ITM->PORT[Channel].u32 = *reinterpret_cast<u32*>(&value);
#endif
    }
};
