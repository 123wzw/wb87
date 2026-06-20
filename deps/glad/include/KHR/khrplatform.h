#ifndef __khrplatform_h_
#define __khrplatform_h_

#if defined(__WIN32__) || defined(_WIN32) || defined(WIN32) || defined(_WINDOWS_)
typedef int            khronos_int32_t;
typedef unsigned int   khronos_uint32_t;
typedef long long      khronos_int64_t;
typedef unsigned long long khronos_uint64_t;
typedef signed char    khronos_int8_t;
typedef unsigned char  khronos_uint8_t;
typedef signed short   khronos_int16_t;
typedef unsigned short khronos_uint16_t;
typedef unsigned long  khronos_utime_nanoseconds_t;
typedef unsigned long long khronos_uintptr_t;
typedef signed long long   khronos_intptr_t;
typedef signed long long   khronos_ssize_t;
#else
#include <stdint.h>
typedef int32_t  khronos_int32_t;
typedef uint32_t khronos_uint32_t;
typedef int64_t  khronos_int64_t;
typedef uint64_t khronos_uint64_t;
typedef int8_t   khronos_int8_t;
typedef uint8_t  khronos_uint8_t;
typedef int16_t  khronos_int16_t;
typedef uint16_t khronos_uint16_t;
typedef unsigned long  khronos_utime_nanoseconds_t;
typedef uintptr_t      khronos_uintptr_t;
typedef intptr_t       khronos_intptr_t;
typedef ptrdiff_t      khronos_ssize_t;
#endif

typedef unsigned int khronos_uint;
typedef float        khronos_float_t;

#if defined(_WIN32) && !defined(__SCITECH_SNAP__)
#define KHRONOS_APICALL __declspec(dllimport)
#elif defined(__SYMBIAN32__)
#define KHRONOS_APICALL IMPORT_C
#elif defined(__ANDROID__)
#include <sys/cdefs.h>
#define KHRONOS_APICALL __attribute__((visibility("default")))
#else
#define KHRONOS_APICALL
#endif

#if defined(_WIN32) && !defined(_WIN32_WCE) && !defined(__SCITECH_SNAP__)
#define KHRONOS_APIENTRY __stdcall
#else
#define KHRONOS_APIENTRY
#endif

#define KHRONOS_APIATTRIBUTES

#endif
