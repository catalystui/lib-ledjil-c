# LEDJLIB

Synchronous scoped Result logging and routing.

**C header:** `ledjlib.h`  
**C++ header:** `ledjlib.hpp`  
**C++ namespace:** `catalyst`  
**Library:** `ledj` (CMake targets `Catalyst::ledj_static` and `Catalyst::ledj_shared`)  
**Dependencies:** `Catalyst::catalyst` (Core definitions)

## Usage Notes

Use direct logging for an unfiltered callback, or routing for caller-selected levels, numeric scope limits, and ordered fanout. Lédjil does not emit records automatically, allocate storage, or manage output. A diagnostic level is chosen explicitly by the caller and is separate from the Result's status. A numeric scope is separate from the Result's context byte.

The caller owns the bindings, arrays, callbacks, and contexts. Calls are synchronous on the submitting thread; sinks must return normally and must not mutate the active configuration. Concurrent calls may enter the same sink concurrently. Keep configuration stable during every call and synchronize shared sink state as needed. Lédjil does not use global state.

## Types

- [`LEDJLIB_LOG_SINK`](#ledjlib_log_sink): scoped Result callback.
- [`LEDJLIB_LOGGER`](#ledjlib_logger): sink and context binding.
- [`LEDJLIB_LOG_LEVEL`](#ledjlib_log_level): ordered diagnostic level for routing.
- [`LEDJLIB_LOG_SCOPE_LEVEL`](#ledjlib_log_scope_level): exact scope and its delivery limit.
- [`LEDJLIB_LOG_ROUTE_SINK`](#ledjlib_log_route_sink): callback for a leveled scoped Result.
- [`LEDJLIB_LOG_ROUTE`](#ledjlib_log_route): routing callback and context binding.
- [`LEDJLIB_LOG_ROUTER`](#ledjlib_log_router): limits and ordered route array.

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

### LEDJLIB_LOG_LEVEL

A byte-sized numeric diagnostic level. Values increase from the most serious diagnostic to the most verbose. A limit allows only the nonzero levels at or below it.

```c
typedef CATALYST_BYTE LEDJLIB_LOG_LEVEL;
```

- `LEDJLIB_LOG_LEVEL_NONE` (0): disables delivery; submitting this level has no effect.
- `LEDJLIB_LOG_LEVEL_CRITICAL` (1): critical diagnostics.
- `LEDJLIB_LOG_LEVEL_ERROR` (2): error diagnostics.
- `LEDJLIB_LOG_LEVEL_WARNING` (3): warning diagnostics.
- `LEDJLIB_LOG_LEVEL_INFO` (4): information.
- `LEDJLIB_LOG_LEVEL_DEBUG` (5): debugging details.
- `LEDJLIB_LOG_LEVEL_VERBOSE` (6): verbose details.

**C++ equivalent:** `catalyst::LOG_LEVEL` and the corresponding `catalyst::LOG_LEVEL_*` constants.

### LEDJLIB_LOG_SCOPE_LEVEL

Sets an additional delivery limit for one scope.

```c
typedef struct LEDJLIB_LOG_SCOPE_LEVEL {
    CATALYST_NUINT scope;
    LEDJLIB_LOG_LEVEL level;
} LEDJLIB_LOG_SCOPE_LEVEL;
```

**`scope`:** Exact caller-defined numeric identifier, including zero.\
**`level`:** Defined delivery limit, additionally constrained by the global limit.\
**C++ equivalent:** `catalyst::LOG_SCOPE_LEVEL`.

### LEDJLIB_LOG_ROUTE_SINK

Receives one admitted record synchronously.

```c
typedef void (*LEDJLIB_LOG_ROUTE_SINK)(void* context, CATALYST_NUINT scope, LEDJLIB_LOG_LEVEL level, CATALYST_RESULT result);
```

**Context:** Borrowed route data; may be null if the callback supports it.\
**Scope:** Caller-defined numeric identifier, passed unchanged.\
**Level:** Explicit level selected by the submitting caller.\
**Result:** Core Result by value, with all four bytes unchanged.\
**C++ equivalent:** `catalyst::LOG_ROUTE_SINK`.

### LEDJLIB_LOG_ROUTE

Binds a routing callback to its context.

```c
typedef struct LEDJLIB_LOG_ROUTE {
    LEDJLIB_LOG_ROUTE_SINK sink;
    void* context;
} LEDJLIB_LOG_ROUTE;
```

**`sink`:** Non-null callback.\
**`context`:** Borrowed caller data passed unchanged to the callback.\
**C++ equivalent:** `catalyst::LOG_ROUTE`.

### LEDJLIB_LOG_ROUTER

Sets the application's delivery limits and output routes; the caller initializes the fields directly.

```c
typedef struct LEDJLIB_LOG_ROUTER {
    LEDJLIB_LOG_LEVEL level;
    const LEDJLIB_LOG_SCOPE_LEVEL* scopes;
    CATALYST_NUINT scope_count;
    const LEDJLIB_LOG_ROUTE* routes;
    CATALYST_NUINT route_count;
} LEDJLIB_LOG_ROUTER;
```

**`level`:** Defined global delivery limit; `NONE` disables all delivery.\
**`scopes`:** Borrowed array of defined limits for distinct scopes; null is allowed when `scope_count` is zero.\
**`scope_count`:** Number of readable entries in `scopes`.\
**`routes`:** Borrowed array of initialized sink bindings; null is allowed when `route_count` is zero.\
**`route_count`:** Number of readable entries in `routes`.\
**C++ equivalent:** `catalyst::LOG_ROUTER`.

## Functions

- [`ledj_log_write`](#ledj_log_write): submits one scoped Result directly.
- [`ledj_log_route`](#ledj_log_route): filters and routes one explicitly leveled Result.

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

### ledj_log_route

Delivers a record only if the level is not `NONE`, is permitted globally, and is permitted by the matching scope limit when one exists. An unmatched scope uses the global limit alone. Delivery calls each route in array order, once per entry; duplicate bindings are not combined. An empty route array is a no-op. The function reports no Result and does not infer a level from the provided Result.

```c
void ledj_log_route(const LEDJLIB_LOG_ROUTER* router, CATALYST_NUINT scope, LEDJLIB_LOG_LEVEL level, CATALYST_RESULT result);
```

**Parameters:**

- `router`: Non-null pointer to an initialized router, its readable arrays, and valid callback bindings for the duration of the call.
- `scope`: Caller-defined numeric identifier, including zero.
- `level`: One of the defined diagnostic levels.
- `result`: The caller-selected Result to deliver unchanged; submission is always explicit.

**C++ equivalent:** `catalyst::log_route`.

**See Also:** [`ledj_log_write`](#ledj_log_write).
