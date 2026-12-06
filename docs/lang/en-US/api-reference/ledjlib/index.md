# LEDJLIB

Synchronous scoped Result logging.

**C header:** `ledjlib.h`  
**C++ header:** `ledjlib.hpp`  
**C++ namespace:** `catalyst`  
**Library:** `ledj` (CMake targets `Catalyst::ledj_static` and `Catalyst::ledj_shared`)  
**Dependencies:** `Catalyst::catalyst` (Core definitions)

## Usage Notes

Lédjil forwards selected records to a caller-provided sink. It does not filter severity, emit records automatically, allocate storage, or manage output. Use the Result status to interpret severity and a caller-defined numeric scope to identify the component. The scope is separate from the Result's context byte.

The caller owns the logger, the callback, and its context. Calls are synchronous on the submitting thread; the sink must return normally. Concurrent calls may enter the same sink concurrently. Keep the logger stable during every call and synchronize shared sink state as needed. Lédjil does not use global state.

## Types

- [`LEDJLIB_LOG_SINK`](#ledjlib_log_sink): scoped Result callback.
- [`LEDJLIB_LOGGER`](#ledjlib_logger): sink and context binding.

### LEDJLIB_LOG_SINK

Receives one scoped Result.

```c
typedef void (*LEDJLIB_LOG_SINK)(void* context, CATALYST_NUINT scope, CATALYST_RESULT result);
```

**Context:** Borrowed opaque pointer from the logger; may be null if supported by the callback.  
**Scope:** Caller-defined numeric identifier, passed unchanged.  
**Result:** Core Result by value, with all four bytes unchanged.  
**C++ equivalent:** `catalyst::LOG_SINK`.

### LEDJLIB_LOGGER

Binds a sink to its context; the caller can initialize both fields directly.

```c
typedef struct LEDJLIB_LOGGER {
    LEDJLIB_LOG_SINK sink;
    void* context;
} LEDJLIB_LOGGER;
```

**`sink`:** Non-null callback.  
**`context`:** Borrowed caller data passed unchanged to the callback.  
**C++ equivalent:** `catalyst::LOGGER`.

## Functions

- [`ledj_log_write`](#ledj_log_write): submits one scoped Result.

### ledj_log_write

Calls the logger's sink exactly once. Lédjil has no output or failure channel of its own; the sink owns any delivery or storage policy.

```c
void ledj_log_write(const LEDJLIB_LOGGER* logger, CATALYST_NUINT scope, CATALYST_RESULT result);
```

**Parameters:**

- `logger`: Non-null pointer to an initialized binding whose non-null callback and context are valid for the call.
- `scope`: Caller-defined numeric identifier.
- `result`: Result to submit unchanged. The caller decides which Results to record.

**C++ equivalent:** `catalyst::log_write`.
