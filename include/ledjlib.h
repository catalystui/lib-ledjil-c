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

/** Ordered diagnostic level independently selected by a log caller. */
typedef CATALYST_BYTE LEDJLIB_LOG_LEVEL;
#define LEDJLIB_LOG_LEVEL_NONE     ((LEDJLIB_LOG_LEVEL) 0)
#define LEDJLIB_LOG_LEVEL_CRITICAL ((LEDJLIB_LOG_LEVEL) 1)
#define LEDJLIB_LOG_LEVEL_ERROR    ((LEDJLIB_LOG_LEVEL) 2)
#define LEDJLIB_LOG_LEVEL_WARNING  ((LEDJLIB_LOG_LEVEL) 3)
#define LEDJLIB_LOG_LEVEL_INFO     ((LEDJLIB_LOG_LEVEL) 4)
#define LEDJLIB_LOG_LEVEL_DEBUG    ((LEDJLIB_LOG_LEVEL) 5)
#define LEDJLIB_LOG_LEVEL_VERBOSE  ((LEDJLIB_LOG_LEVEL) 6)

/** Limits delivery for one caller-defined numeric scope. */
typedef struct LEDJLIB_LOG_SCOPE_LEVEL {
    CATALYST_NUINT scope;
    LEDJLIB_LOG_LEVEL level;
} LEDJLIB_LOG_SCOPE_LEVEL;

/** Receives one explicitly leveled scoped Result and a caller's opaque context. */
typedef void (*LEDJLIB_LOG_ROUTE_SINK)(void* context, CATALYST_NUINT scope, LEDJLIB_LOG_LEVEL level, CATALYST_RESULT result);

/** Binds a leveled routing sink to its borrowed context. */
typedef struct LEDJLIB_LOG_ROUTE {
    LEDJLIB_LOG_ROUTE_SINK sink;
    void* context;
} LEDJLIB_LOG_ROUTE;

/** Binds the global and scope limits to an ordered array of caller-owned routes. */
typedef struct LEDJLIB_LOG_ROUTER {
    LEDJLIB_LOG_LEVEL level;
    const LEDJLIB_LOG_SCOPE_LEVEL* scopes;
    CATALYST_NUINT scope_count;
    const LEDJLIB_LOG_ROUTE* routes;
    CATALYST_NUINT route_count;
} LEDJLIB_LOG_ROUTER;

/** Submit a leveled Result to every route if its global and scope limits allow it. */
LEDJLIB_API void ledj_log_route(const LEDJLIB_LOG_ROUTER* router, CATALYST_NUINT scope, LEDJLIB_LOG_LEVEL level, CATALYST_RESULT result);

#ifdef __cplusplus
}
#endif
#endif
