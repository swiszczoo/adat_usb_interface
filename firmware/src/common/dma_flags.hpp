#pragma once
#include "num_types.hpp"

#include <stm32f4xx_ll_dma.h>

#include <cassert>

inline bool IsDMATCFlagSet(DMA_TypeDef* dma, int stream)
{
    switch (stream) {
    case 0:
        return LL_DMA_IsActiveFlag_TC0(dma);
    case 1:
        return LL_DMA_IsActiveFlag_TC1(dma);
    case 2:
        return LL_DMA_IsActiveFlag_TC2(dma);
    case 3:
        return LL_DMA_IsActiveFlag_TC3(dma);
    case 4:
        return LL_DMA_IsActiveFlag_TC4(dma);
    case 5:
        return LL_DMA_IsActiveFlag_TC5(dma);
    case 6:
        return LL_DMA_IsActiveFlag_TC6(dma);
    case 7:
        return LL_DMA_IsActiveFlag_TC7(dma);
    }

    assert(false);
    return false;
}

inline bool IsDMATEFlagSet(DMA_TypeDef* dma, int stream)
{
    switch (stream) {
    case 0:
        return LL_DMA_IsActiveFlag_TE0(dma);
    case 1:
        return LL_DMA_IsActiveFlag_TE1(dma);
    case 2:
        return LL_DMA_IsActiveFlag_TE2(dma);
    case 3:
        return LL_DMA_IsActiveFlag_TE3(dma);
    case 4:
        return LL_DMA_IsActiveFlag_TE4(dma);
    case 5:
        return LL_DMA_IsActiveFlag_TE5(dma);
    case 6:
        return LL_DMA_IsActiveFlag_TE6(dma);
    case 7:
        return LL_DMA_IsActiveFlag_TE7(dma);
    }

    assert(false);
    return false;
}

inline void ClearDMATCFlag(DMA_TypeDef* dma, int stream)
{
    switch (stream) {
    case 0:
        return LL_DMA_ClearFlag_TC0(dma);
    case 1:
        return LL_DMA_ClearFlag_TC1(dma);
    case 2:
        return LL_DMA_ClearFlag_TC2(dma);
    case 3:
        return LL_DMA_ClearFlag_TC3(dma);
    case 4:
        return LL_DMA_ClearFlag_TC4(dma);
    case 5:
        return LL_DMA_ClearFlag_TC5(dma);
    case 6:
        return LL_DMA_ClearFlag_TC6(dma);
    case 7:
        return LL_DMA_ClearFlag_TC7(dma);
    }
}

inline void ClearDMATEFlag(DMA_TypeDef* dma, int stream)
{
    switch (stream) {
    case 0:
        return LL_DMA_ClearFlag_TE0(dma);
    case 1:
        return LL_DMA_ClearFlag_TE1(dma);
    case 2:
        return LL_DMA_ClearFlag_TE2(dma);
    case 3:
        return LL_DMA_ClearFlag_TE3(dma);
    case 4:
        return LL_DMA_ClearFlag_TE4(dma);
    case 5:
        return LL_DMA_ClearFlag_TE5(dma);
    case 6:
        return LL_DMA_ClearFlag_TE6(dma);
    case 7:
        return LL_DMA_ClearFlag_TE7(dma);
    }
}

template <typename T>
inline u32 DMAAddr(T* ptr)
{
    return reinterpret_cast<u32>(ptr);
}
