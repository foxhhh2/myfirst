#pragma once

#if defined __GNUC__ || defined __llvm__
#define FOX_LIKELY(x)       __builtin_expect(!!(x),1)
#define FOX_UNLIKELY(x)     __builtin_expect(!!(x),0)
#else
#define FOX_LIKELY(x)       (x)
#define FOX_UNLIKELY(x)     (x)
#endif
