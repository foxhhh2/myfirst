#pragma once

#include "server/logdefine.h"

#if defined __GNUC__ || defined __llvm__
#define FOX_LIKELY(x)       __builtin_expect(!!(x),1)
#define FOX_UNLIKELY(x)     __builtin_expect(!!(x),0)
#else
#define FOX_LIKELY(x)       (x)
#define FOX_UNLIKELY(x)     (x)
#endif

//======================== endian ================================
#define FOX_LITTLE_ENDIAN __ORDER_LITTLE_ENDIAN__
#define FOX_BIG_ENDIAN __ORDER_BIG_ENDIAN__
#if __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    #define FOX_BYTE_ORDER __ORDER_LITTLE_ENDIAN__
#elif __BYTE_ORDER__==__ORDER_BIG_ENDIAN__
    #define FOX_BYTE_ORDER __ORDER_BIG_ENDIAN__
#else
    LOG_ERROR(LOGGER_ROOT)<<"Unknow endian";
#endif

//======================= errno ===================================
#define FDNOCONN 150
