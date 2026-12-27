#pragma once

#if defined(_DEBUG) && !defined(__clang__)
#define OPTIMIZED __attribute__((optimize("Ofast")))
#else
#define OPTIMIZED
#endif
