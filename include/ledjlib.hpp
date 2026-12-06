#ifndef LEDJLIB_HPP
#define LEDJLIB_HPP
#include "catalyst.hpp"
#include "ledjlib.h"

namespace catalyst {

/** Receives one scoped Result and the caller's opaque context. */
typedef ::LEDJLIB_LOG_SINK LOG_SINK;

/** Binds a caller-managed logging sink to its opaque context. */
typedef ::LEDJLIB_LOGGER LOGGER;

/** Submit one scoped Result synchronously to the initialized logger's sink. */
inline void log_write(const LOGGER* logger, NUINT scope, ::CATALYST_RESULT result) {
    ::ledj_log_write(logger, scope, result);
}

/** Ordered diagnostic level independently selected by a log caller. */
typedef ::LEDJLIB_LOG_LEVEL LOG_LEVEL;
const LOG_LEVEL LOG_LEVEL_NONE     = LEDJLIB_LOG_LEVEL_NONE;
const LOG_LEVEL LOG_LEVEL_CRITICAL = LEDJLIB_LOG_LEVEL_CRITICAL;
const LOG_LEVEL LOG_LEVEL_ERROR    = LEDJLIB_LOG_LEVEL_ERROR;
const LOG_LEVEL LOG_LEVEL_WARNING  = LEDJLIB_LOG_LEVEL_WARNING;
const LOG_LEVEL LOG_LEVEL_INFO     = LEDJLIB_LOG_LEVEL_INFO;
const LOG_LEVEL LOG_LEVEL_DEBUG    = LEDJLIB_LOG_LEVEL_DEBUG;
const LOG_LEVEL LOG_LEVEL_VERBOSE  = LEDJLIB_LOG_LEVEL_VERBOSE;

/** Limits delivery for one caller-defined numeric scope. */
typedef ::LEDJLIB_LOG_SCOPE_LEVEL LOG_SCOPE_LEVEL;

/** Receives one explicitly leveled scoped Result and a caller's opaque context. */
typedef ::LEDJLIB_LOG_ROUTE_SINK LOG_ROUTE_SINK;

/** Binds a leveled routing sink to its borrowed context. */
typedef ::LEDJLIB_LOG_ROUTE LOG_ROUTE;

/** Binds the global and scope limits to an ordered array of caller-owned routes. */
typedef ::LEDJLIB_LOG_ROUTER LOG_ROUTER;

/** Submit a leveled Result to every route if its global and scope limits allow it. */
inline void log_route(const LOG_ROUTER* router, NUINT scope, LOG_LEVEL level, ::CATALYST_RESULT result) {
    ::ledj_log_route(router, scope, level, result);
}

}
#endif
