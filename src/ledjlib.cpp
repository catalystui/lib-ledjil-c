#include "ledjlib.hpp"

using namespace catalyst;

void ledj_log_write(const LEDJLIB_LOGGER* logger, NUINT scope, CATALYST_RESULT result) {
    logger->sink(logger->context, scope, result);
}
