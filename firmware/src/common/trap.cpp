#include "trap.hpp"

#include <stm32f4xx.h>

[[noreturn]] void Trap()
{
    __disable_irq();

    __asm("bkpt #0");

    while (true) {}
}
