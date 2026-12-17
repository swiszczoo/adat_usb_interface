#pragma once

#if defined(_DEBUG) && !defined(__clang__)
#define OPTIMIZED __attribute__((optimize("O3")))
#else
#define OPTIMIZED
#endif
