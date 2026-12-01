#ifndef __QHAL_TYPES_H__
#define __QHAL_TYPES_H__
#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include "qhal_sdk_config.h"

#ifndef UNUSED
#define UNUSED(x) (void)(x)
#endif
typedef uint8_t quint8_t;
typedef int8_t  qint8_t;
typedef uint16_t quint16_t;
typedef int16_t  qint16_t;
typedef uint32_t quint32_t;
typedef int  qint32_t;
typedef uint64_t quint64_t;
typedef int64_t  qint64_t;
#define pointer_t long int
#define qbool bool
#define oprt_ret qint32_t

#define PRINTF_FD "%ld"

#define FUNCTION_ATTR_ROM
#define FUNCTION_ATTR_RAM
#define SOCKET_FD_INVALID ((pointer_t) - 1)

#define HAL_SPRINTF sprintf
#define HAL_SNPRINTF snprintf
#define HAL_VSNPRINTF vsnprintf

#endif/*__QHAL_TYPES_H__*/
