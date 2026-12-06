#include "ledjlib.hpp"

using namespace catalyst;

void ledj_log_write(const LEDJLIB_LOGGER* logger, NUINT scope, CATALYST_RESULT result) {
    logger->sink(logger->context, scope, result);
}

void ledj_log_route(const LEDJLIB_LOG_ROUTER* router, NUINT scope, LOG_LEVEL level, CATALYST_RESULT result) {
    if (level == LOG_LEVEL_NONE || level > router->level || router->route_count == 0) return;
    for (NUINT index = 0; index < router->scope_count; ++index) {
        const LOG_SCOPE_LEVEL* limit = &router->scopes[index];
        if (limit->scope != scope) continue;
        if (level > limit->level) return;
        break;
    }

    for (NUINT index = 0; index < router->route_count; ++index) {
        const LOG_ROUTE* route = &router->routes[index];
        route->sink(route->context, scope, level, result);
    }
}
