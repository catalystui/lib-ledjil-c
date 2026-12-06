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

}
#endif
