#include "ledjlib.hpp"
#include "cattelib.h"
#include <stdio.h>

using namespace catalyst;

static BOOL log_admits(LOG_LEVEL global, const LOG_SCOPE_LEVEL* scopes, NUINT count, NUINT scope, LOG_LEVEL level) {
    if (level == LOG_LEVEL_NONE || level > global) return FALSE;
    for (NUINT index = 0; index < count; ++index) {
        if (scopes[index].scope == scope) return level <= scopes[index].level;
    }
    return TRUE;
}

void ledj_log_write(const LEDJLIB_LOGGER* logger, NUINT scope, CATALYST_RESULT result) {
    logger->sink(logger->context, scope, result);
}

void ledj_log_route(const LEDJLIB_LOG_ROUTER* router, NUINT scope, LOG_LEVEL level, CATALYST_RESULT result) {
    if (router->route_count == 0 || !log_admits(router->level, router->scopes, router->scope_count, scope, level)) return;
    for (NUINT index = 0; index < router->route_count; ++index) {
        const LOG_ROUTE* route = &router->routes[index];
        route->sink(route->context, scope, level, result);
    }
}

static BOOL log_text_valid(LEDJLIB_LOG_TEXT text) {
    NUINT index = 0;
    while (index < text.length) {
        if (text.data[index] < (BYTE) 0x80) {
            ++index;
            continue;
        }
        CATALYST_UTF8_CODE_UNIT code[5] = { 0, 0, 0, 0, 0 };
        NUINT width = (NUINT) (text.length - index);
        if (width > (NUINT) 4) width = (NUINT) 4;
        for (NUINT j = 0; j < width; ++j) code[j] = text.data[index + j];
        CODEPOINT scalar;
        NUINT used;
        RESULT decoded = catte_utf8_decode(code, &scalar, &used);
        if (!status_code_is_success(decoded.status) || used == 0 || used > width) return FALSE;
        index += used;
    }
    return TRUE;
}

static BOOL log_event_admits(const LEDJLIB_LOG_EVENT_ROUTER* router, const LEDJLIB_LOG_EVENT* event) {
    return router->route_count != 0 && log_admits(router->level, router->scopes, router->scope_count, event->scope, event->level);
}

static BYTE log_event_invalid_text(const LEDJLIB_LOG_EVENT* event) {
    if (!log_text_valid(event->message)) return (BYTE) 1;
    if (!log_text_valid(event->file)) return (BYTE) 2;
    if (!log_text_valid(event->method)) return (BYTE) 3;
    if (!log_text_valid(event->thread)) return (BYTE) 4;
    if (!log_text_valid(event->stack)) return (BYTE) 5;
    return (BYTE) 0;
}

static void log_event_deliver(const LEDJLIB_LOG_EVENT_ROUTER* router, const LEDJLIB_LOG_EVENT* event) {
    for (NUINT index = 0; index < router->route_count; ++index) {
        const LEDJLIB_LOG_EVENT_ROUTE* route = &router->routes[index];
        route->sink(route->context, event);
    }
}

CATALYST_RESULT ledj_log_event_route(const LEDJLIB_LOG_EVENT_ROUTER* router, const LEDJLIB_LOG_EVENT* event) {
    if (!log_event_admits(router, event)) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x01, 0x01, 0);
    BYTE invalid = log_event_invalid_text(event);
    if (invalid != 0) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, invalid);
    log_event_deliver(router, event);
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
}

static BOOL log_stream_bytes(FILE* stream, LEDJLIB_LOG_TEXT span) {
    return span.length == 0 || fwrite(span.data, 1, span.length, stream) == span.length;
}

static BOOL log_stream_label(FILE* stream, LEDJLIB_LOG_TEXT span) {
    if (span.length == 0) return TRUE;
    return fwrite("[", 1, 1, stream) == 1 && log_stream_bytes(stream, span) && fwrite("] ", 1, 2, stream) == 2;
}

CATALYST_RESULT ledj_log_stream_write(void* stream, const LEDJLIB_LOG_EVENT* event) {
    BYTE invalid = log_event_invalid_text(event);
    if (invalid != 0) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 0x01, invalid);
    FILE* out = (FILE*) stream;
    if (!log_stream_label(out, event->thread)) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x02, 0);
    if (!log_stream_label(out, event->file)) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x03, 0);
    if (!log_stream_label(out, event->method)) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x04, 0);
    if (!log_stream_bytes(out, event->message) || fwrite("\n", 1, 1, out) != 1) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x05, 0);
    if (event->stack.length != 0 && (!log_stream_bytes(out, event->stack) || fwrite("\n", 1, 1, out) != 1)) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x06, 0);
    if (fflush(out) != 0) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x02, 0x07, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x08, 0);
}

#if LEDJLIB_HAS_ASYNC
static BOOL log_async_ready(CATMMLIB_POINTERW argument) {
    const LEDJLIB_LOG_ASYNC* worker = (const LEDJLIB_LOG_ASYNC*) argument;
    return !worker->accepting || worker->queue.length != 0;
}

static void log_async_worker(CATMMLIB_POINTERW argument) {
    LEDJLIB_LOG_ASYNC* worker = (LEDJLIB_LOG_ASYNC*) argument;
    cattr_monitor_lock(&worker->monitor);
    for (;;) {
        RESULT wait = cattr_monitor_wait(&worker->monitor, CATALYST_NUINT_MAX, log_async_ready, worker);
        if (!status_code_is_success(wait.status)) {
            worker->wait = wait;
            worker->accepting = FALSE;
        }
        if (worker->queue.length == 0) break;
        LEDJLIB_LOG_EVENT event;
        catmm_copy(&event, catrl_queue_peek(&worker->queue), sizeof(LEDJLIB_LOG_EVENT));
        cattr_monitor_unlock(&worker->monitor);
        log_event_deliver(worker->router, &event);
        cattr_monitor_lock(&worker->monitor);
        /* Keep the head slot occupied until every sink has finished reading its copy. */
        catrl_queue_dequeue(&worker->queue, &event);
    }
    cattr_monitor_unlock(&worker->monitor);
}

static CATALYST_RESULT log_async_release(LEDJLIB_LOG_ASYNC* worker) {
    if (worker->started) {
        RESULT result = cattr_thread_wait(&worker->thread);
        if (!status_code_is_success(result.status)) return RESULT(result.status, 0x05, 0x01, result.detail);
        worker->started = FALSE;
    }
    RESULT result = cattr_thread_free(&worker->thread);
    if (!status_code_is_success(result.status)) return RESULT(result.status, 0x05, 0x02, result.detail);
    result = cattr_process_free(&worker->process);
    if (!status_code_is_success(result.status)) return RESULT(result.status, 0x05, 0x03, result.detail);
    result = cattr_monitor_free(&worker->monitor);
    if (!status_code_is_success(result.status)) return RESULT(result.status, 0x05, 0x04, result.detail);
    result = catrl_queue_free(&worker->queue);
    if (!status_code_is_success(result.status)) return RESULT(result.status, 0x05, 0x05, result.detail);
    if (!status_code_is_success(worker->wait.status)) {
        RESULT wait = worker->wait;
        worker->wait = RESULT(STATUS_CODE_SUCCESS, 0, 0, 0);
        return RESULT(wait.status, 0x05, 0x06, wait.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x07, 0);
}

static CATALYST_RESULT log_async_start_failure(LEDJLIB_LOG_ASYNC* worker, CATALYST_RESULT failure, BYTE operation) {
    worker->accepting = FALSE;
    RESULT release = log_async_release(worker);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, (BYTE) (0x08 + release.operation), release.detail);
    return RESULT(failure.status, 0x03, operation, failure.detail);
}

CATALYST_RESULT ledj_log_async_start(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT_ROUTER* router, NUINT capacity, BYTE* storage, NUINT storage_size, NUINT text_capacity) {
    worker->process.state = 0;
    worker->thread.state = 0;
    worker->monitor.state = 0;
    catrl_queue_init(&worker->queue, sizeof(LEDJLIB_LOG_EVENT));
    worker->router = router;
    worker->storage = storage;
    worker->text_capacity = text_capacity;
    worker->slot = 0;
    worker->accepting = FALSE;
    worker->started = FALSE;
    worker->wait = RESULT(STATUS_CODE_SUCCESS, 0, 0, 0);
    if (capacity == 0) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03, 0x01, 2);
    if (text_capacity != 0 && capacity > (NUINT) (storage_size / text_capacity)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x02, 0);
    RESULT step = catrl_queue_expand(&worker->queue, capacity);
    if (!status_code_is_success(step.status)) return log_async_start_failure(worker, step, 0x03);
    step = cattr_monitor_create(&worker->monitor);
    if (!status_code_is_success(step.status)) return log_async_start_failure(worker, step, 0x04);
    step = cattr_process_current(&worker->process);
    if (!status_code_is_success(step.status)) return log_async_start_failure(worker, step, 0x05);
    step = cattr_thread_create(&worker->thread, &worker->process, (CATTRLIB_POINTERX) log_async_worker, worker);
    if (!status_code_is_success(step.status)) return log_async_start_failure(worker, step, 0x06);
    worker->accepting = TRUE;
    step = cattr_thread_start(&worker->thread);
    if (!status_code_is_success(step.status)) return log_async_start_failure(worker, step, 0x07);
    worker->started = TRUE;
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x08, 0);
}

static BOOL log_async_event_fits(const LEDJLIB_LOG_EVENT* event, NUINT available) {
    if (event->message.length > available) return FALSE;
    available -= event->message.length;
    if (event->file.length > available) return FALSE;
    available -= event->file.length;
    if (event->method.length > available) return FALSE;
    available -= event->method.length;
    if (event->thread.length > available) return FALSE;
    available -= event->thread.length;
    return event->stack.length <= available;
}

static void log_async_copy_text(LEDJLIB_LOG_TEXT* text, BYTE** destination) {
    if (text->length == 0) {
        text->data = 0;
        return;
    }
    catmm_copy(*destination, text->data, text->length);
    text->data = *destination;
    *destination += text->length;
}

CATALYST_RESULT ledj_log_async_submit(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT* event) {
    BOOL admitted = log_event_admits(worker->router, event);
    if (admitted) {
        if (!log_async_event_fits(event, worker->text_capacity)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x04, 0x01, 0);
        BYTE invalid = log_event_invalid_text(event);
        if (invalid != 0) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 0x02, invalid);
    }
    cattr_monitor_lock(&worker->monitor);
    if (!worker->accepting) {
        cattr_monitor_unlock(&worker->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x04, 0x03, 0);
    }
    if (!admitted) {
        cattr_monitor_unlock(&worker->monitor);
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x04, 0x04, 0);
    }
    if (worker->queue.length == worker->queue.capacity) {
        cattr_monitor_unlock(&worker->monitor);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x04, 0x05, 0);
    }
    LEDJLIB_LOG_EVENT copy = *event;
    BYTE* destination = worker->text_capacity == 0 ? 0 : worker->storage + (NUINT) (worker->slot * worker->text_capacity);
    log_async_copy_text(&copy.message, &destination);
    log_async_copy_text(&copy.file, &destination);
    log_async_copy_text(&copy.method, &destination);
    log_async_copy_text(&copy.thread, &destination);
    log_async_copy_text(&copy.stack, &destination);
    catrl_queue_enqueue(&worker->queue, &copy);
    if (++worker->slot == worker->queue.capacity) worker->slot = 0;
    cattr_monitor_notify_all(&worker->monitor);
    cattr_monitor_unlock(&worker->monitor);
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x06, 0);
}

void ledj_log_async_close(LEDJLIB_LOG_ASYNC* worker) {
    cattr_monitor_lock(&worker->monitor);
    worker->accepting = FALSE;
    cattr_monitor_notify_all(&worker->monitor);
    cattr_monitor_unlock(&worker->monitor);
}

CATALYST_RESULT ledj_log_async_free(LEDJLIB_LOG_ASYNC* worker) {
    return log_async_release(worker);
}
#endif
