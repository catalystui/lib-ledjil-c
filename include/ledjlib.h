#ifndef LEDJLIB_H
#define LEDJLIB_H
#include "catalyst.h"
#ifndef LEDJLIB_HAS_ASYNC
    #define LEDJLIB_HAS_ASYNC 0
#endif
#if LEDJLIB_HAS_ASYNC
    #include "cattrlib.h"
#endif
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

/** Borrows a bounded UTF-8 span without requiring a terminator. */
typedef struct LEDJLIB_LOG_TEXT {
    const CATALYST_BYTE* data;
    CATALYST_NUINT length;
} LEDJLIB_LOG_TEXT;

/** Describes an explicitly submitted log event and optional caller-provided labels. */
typedef struct LEDJLIB_LOG_EVENT {
    CATALYST_NUINT scope;
    LEDJLIB_LOG_LEVEL level;
    CATALYST_RESULT result;
    LEDJLIB_LOG_TEXT message;
    LEDJLIB_LOG_TEXT file;
    LEDJLIB_LOG_TEXT method;
    CATALYST_NUINT line;
    LEDJLIB_LOG_TEXT thread;
    LEDJLIB_LOG_TEXT stack;
} LEDJLIB_LOG_EVENT;

/** Receives one scoped log event whose text is valid for the duration of the call. */
typedef void (*LEDJLIB_LOG_EVENT_SINK)(void* context, const LEDJLIB_LOG_EVENT* event);

/** Binds an event sink to its borrowed context. */
typedef struct LEDJLIB_LOG_EVENT_ROUTE {
    LEDJLIB_LOG_EVENT_SINK sink;
    void* context;
} LEDJLIB_LOG_EVENT_ROUTE;

/** Binds diagnostic limits and an ordered array of caller-owned event routes. */
typedef struct LEDJLIB_LOG_EVENT_ROUTER {
    LEDJLIB_LOG_LEVEL level;
    const LEDJLIB_LOG_SCOPE_LEVEL* scopes;
    CATALYST_NUINT scope_count;
    const LEDJLIB_LOG_EVENT_ROUTE* routes;
    CATALYST_NUINT route_count;
} LEDJLIB_LOG_EVENT_ROUTER;

/** Validate and deliver one admitted event synchronously. */
LEDJLIB_API CATALYST_RESULT ledj_log_event_route(const LEDJLIB_LOG_EVENT_ROUTER* router, const LEDJLIB_LOG_EVENT* event);

/** Write and flush an event to an already open C output stream. */
LEDJLIB_API CATALYST_RESULT ledj_log_stream_write(void* stream, const LEDJLIB_LOG_EVENT* event);

#if LEDJLIB_HAS_ASYNC
/** Owns a worker and bounded FIFO while borrowing event routes and byte storage. */
typedef struct LEDJLIB_LOG_ASYNC {
    CATTRLIB_PROCESS process;
    CATTRLIB_THREAD thread;
    CATTRLIB_MONITOR monitor;
    CATRLLIB_QUEUE queue;
    const LEDJLIB_LOG_EVENT_ROUTER* router;
    CATALYST_BYTE* storage;
    CATALYST_NUINT text_capacity;
    CATALYST_NUINT slot;
    CATALYST_BOOL accepting;
    CATALYST_BOOL started;
    CATALYST_RESULT wait;
} LEDJLIB_LOG_ASYNC;

/** Start a worker using a fixed event count and caller-owned text storage. */
LEDJLIB_API CATALYST_RESULT ledj_log_async_start(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT_ROUTER* router, CATALYST_NUINT capacity, CATALYST_BYTE* storage, CATALYST_NUINT storage_size, CATALYST_NUINT text_capacity);

/** Copy and enqueue one admitted event without waiting for queue space. */
LEDJLIB_API CATALYST_RESULT ledj_log_async_submit(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT* event);

/** Stop accepting new events while allowing the worker to drain queued events. */
LEDJLIB_API void ledj_log_async_close(LEDJLIB_LOG_ASYNC* worker);

/** Join and release the worker after admission closes and producers finish. */
LEDJLIB_API CATALYST_RESULT ledj_log_async_free(LEDJLIB_LOG_ASYNC* worker);
#endif

#ifdef __cplusplus
}
#endif
#endif
