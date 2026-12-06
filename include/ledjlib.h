#ifndef LEDJLIB_H
#define LEDJLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(LEDJLIB_EXPORTS)
        #define LEDJLIB_API __declspec(dllexport)
    #elif defined(LEDJLIB_USE_DLL)
        #define LEDJLIB_API __declspec(dllimport)
    #else
        #define LEDJLIB_API
    #endif
#else
    #define LEDJLIB_API
#endif

/** Receives one scoped Result and the caller's opaque context. */
typedef void (*LEDJLIB_LOG_SINK)(void* context, CATALYST_NUINT scope, CATALYST_RESULT result);

/** Binds a caller-managed logging sink to its opaque context. */
typedef struct LEDJLIB_LOGGER {
    LEDJLIB_LOG_SINK sink;
    void* context;
} LEDJLIB_LOGGER;

/** Submit one scoped Result synchronously to the initialized logger's sink. */
LEDJLIB_API void ledj_log_write(const LEDJLIB_LOGGER* logger, CATALYST_NUINT scope, CATALYST_RESULT result);

#ifdef __cplusplus
}
#endif
#endif
