# LEDJLIB

Scoped Result and UTF-8 diagnostic routing.

**C header:** `ledjlib.h`  
**C++ header:** `ledjlib.hpp`  
**C++ namespace:** `catalyst`  
**Library:** `ledj` (CMake targets `Catalyst::ledj_static` and `Catalyst::ledj_shared`)  
**Dependencies:** Core definitions and CATTELIB; asynchronous routing also uses CATTRLIB, CATRLLIB and CATMMLIB.

## Usage Notes

Use direct logging for an unfiltered callback, or routing for caller-selected levels, numeric scope limits, and ordered fanout. Lédjil emits nothing automatically. Synchronous routing allocates no storage and manages no output. A diagnostic level is chosen explicitly by the caller and is separate from the Result's status. A numeric scope is separate from the Result's context byte.

The caller owns the bindings, arrays, callbacks, and contexts. Synchronous calls enter sinks on the submitting thread. All sinks must return normally and must not mutate the active configuration. Concurrent calls may enter the same sink concurrently. Keep configuration stable during every call and synchronize shared sink state as needed. Lédjil does not use global state.

Use event routing for bounded UTF-8 text and caller-provided source, thread, and stack labels. A filtered event is not decoded. Synchronous delivery borrows text through the call. Async is available only where the matching Core threading target exists; its Core queue allocation is bounded at startup and it copies text into caller-provided storage before reporting admission. File and console output borrow an already open C stream; only the caller opens or closes it.

## Macros

- [`LEDJLIB_HAS_ASYNC`](#ledjlib_has_async): availability of the Core-backed worker.

### LEDJLIB_HAS_ASYNC

The matching CMake target sets this macro to `1` and supplies its thread dependency when supported. Otherwise the header defaults to `0`. Match the library build when consuming it without CMake.

## Types

- [`LEDJLIB_LOG_SINK`](#ledjlib_log_sink): scoped Result callback.
- [`LEDJLIB_LOGGER`](#ledjlib_logger): sink and context binding.
- [`LEDJLIB_LOG_LEVEL`](#ledjlib_log_level): ordered diagnostic level for routing.
- [`LEDJLIB_LOG_SCOPE_LEVEL`](#ledjlib_log_scope_level): exact scope and its delivery limit.
- [`LEDJLIB_LOG_ROUTE_SINK`](#ledjlib_log_route_sink): callback for a leveled scoped Result.
- [`LEDJLIB_LOG_ROUTE`](#ledjlib_log_route): routing callback and context binding.
- [`LEDJLIB_LOG_ROUTER`](#ledjlib_log_router): limits and ordered route array.
- [`LEDJLIB_LOG_TEXT`](#ledjlib_log_text): bounded UTF-8 span.
- [`LEDJLIB_LOG_EVENT`](#ledjlib_log_event): scoped structured log event.
- [`LEDJLIB_LOG_EVENT_SINK`](#ledjlib_log_event_sink): callback for a structured event.
- [`LEDJLIB_LOG_EVENT_ROUTE`](#ledjlib_log_event_route): event sink and context.
- [`LEDJLIB_LOG_EVENT_ROUTER`](#ledjlib_log_event_router): limits and ordered event sinks.
- [`LEDJLIB_LOG_ASYNC`](#ledjlib_log_async): bounded FIFO worker.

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

### LEDJLIB_LOG_TEXT

Read-only input span; no terminator is read or required, and U+0000 is data.

```c
typedef struct LEDJLIB_LOG_TEXT {
    const CATALYST_BYTE* data;
    CATALYST_NUINT length;
} LEDJLIB_LOG_TEXT;
```

**`data`:** Pointer to at least `length` readable bytes; may be null for empty spans.  
**`length`:** Size in bytes.  
**C++ equivalent:** `catalyst::LOG_TEXT`.

### LEDJLIB_LOG_EVENT

The caller supplies every field; no clocks, thread discovery, stack capture, or formatting are implicit.

```c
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
```

**`scope`:** Exact numeric caller identifier.  
**`level`:** Defined diagnostic level, independent of the Result.  
**`result`:** All four bytes pass to every sink unchanged.  
**`message`, `file`, `method`, `thread`, `stack`:** Bounded UTF-8 spans; empty labels are omitted.  
**`line`:** Caller-assigned source line; zero means absent.  
**C++ equivalent:** `catalyst::LOG_EVENT`.

### LEDJLIB_LOG_EVENT_SINK

Receives one admitted event. The context is borrowed from the binding. The event and its text are valid only during the callback. Do not retain pointers; copy independently if needed.

```c
typedef void (*LEDJLIB_LOG_EVENT_SINK)(void* context, const LEDJLIB_LOG_EVENT* event);
```

**C++ equivalent:** `catalyst::LOG_EVENT_SINK`.

### LEDJLIB_LOG_EVENT_ROUTE

Binds one callback to its borrowed context.

```c
typedef struct LEDJLIB_LOG_EVENT_ROUTE {
    LEDJLIB_LOG_EVENT_SINK sink;
    void* context;
} LEDJLIB_LOG_EVENT_ROUTE;
```

**`sink`:** Non-null event callback.  
**`context`:** Opaque caller data.  
**C++ equivalent:** `catalyst::LOG_EVENT_ROUTE`.

### LEDJLIB_LOG_EVENT_ROUTER

Sets global and scope limits and the ordered array of event sinks.

```c
typedef struct LEDJLIB_LOG_EVENT_ROUTER {
    LEDJLIB_LOG_LEVEL level;
    const LEDJLIB_LOG_SCOPE_LEVEL* scopes;
    CATALYST_NUINT scope_count;
    const LEDJLIB_LOG_EVENT_ROUTE* routes;
    CATALYST_NUINT route_count;
} LEDJLIB_LOG_EVENT_ROUTER;
```

**`level`:** Defined global limit.  
**`scopes`:** Readable borrowed array of `scope_count` distinct scope limits, or null if the count is zero.  
**`routes`:** Readable borrowed array of `route_count` initialized bindings, or null if the count is zero.  
**C++ equivalent:** `catalyst::LOG_EVENT_ROUTER`.

### LEDJLIB_LOG_ASYNC

Owns Core thread, process, monitor, and FIFO resources. It is caller-allocated, non-movable after startup, and borrows router and byte storage until release. Its fields are internal and must not be changed.

<span data-heading-badge="LEDJLIB_HAS_ASYNC" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires LEDJLIB_HAS_ASYNC to be 1"></span>

```c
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
```

**C++ equivalent:** `catalyst::LOG_ASYNC`.

## Functions

- [`ledj_log_write`](#ledj_log_write): submits one scoped Result directly.
- [`ledj_log_route`](#ledj_log_route): filters and routes one explicitly leveled Result.
- [`ledj_log_event_route`](#ledj_log_event_route): route an event.
- [`ledj_log_stream_write`](#ledj_log_stream_write): write an event to a borrowed stream.
- [`ledj_log_async_start`](#ledj_log_async_start): launch a bounded worker.
- [`ledj_log_async_submit`](#ledj_log_async_submit): admit an event to its FIFO.
- [`ledj_log_async_close`](#ledj_log_async_close): close admission.
- [`ledj_log_async_free`](#ledj_log_async_free): join and release.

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

### ledj_log_event_route

If admitted, validates all five spans before invoking sinks on the calling thread. Sinks run in array order. The router and event cannot change during delivery.

```c
CATALYST_RESULT ledj_log_event_route(const LEDJLIB_LOG_EVENT_ROUTER* router, const LEDJLIB_LOG_EVENT* event);
```

**Parameters:**

- `router`: Initialized stable routing policy.  
- `event`: Readable event and borrowed text extents.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01010100` | `SUCCESS_NOOP`: Not admitted | Filter event | — |
| `0x830102DD` | `ERROR_MALFORMED_INPUT`: Invalid UTF-8 | Validate event | 1: message; 2: file; 3: method; 4: thread; 5: stack |
| `0x00010300` | `SUCCESS`: Delivered | Invoke ordered sinks | — |

### ledj_log_stream_write

Validates all spans before output. Writes nonempty thread, file and method labels in brackets, then the raw message and a line feed. A nonempty stack is written on the following line. The numeric scope, level, Result and source line remain available to structured sinks; they are not automatically formatted here. Use a binary stream to preserve exact bytes on platforms with text translation. An I/O failure may leave partial output. Concurrent users must serialize complete records.

```c
CATALYST_RESULT ledj_log_stream_write(void* stream, const LEDJLIB_LOG_EVENT* event);
```

**Parameters:**

- `stream`: A borrowed `FILE*` open for byte output, passed as an opaque pointer.  
- `event`: Readable event and borrowed text extents.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x830201DD` | `ERROR_MALFORMED_INPUT`: Invalid UTF-8 | Validate event | 1: message; 2: file; 3: method; 4: thread; 5: stack |
| `0xA0020200` | `ERROR_IO_ERROR`: Short write | Write thread label | — |
| `0xA0020300` | `ERROR_IO_ERROR`: Short write | Write file label | — |
| `0xA0020400` | `ERROR_IO_ERROR`: Short write | Write method label | — |
| `0xA0020500` | `ERROR_IO_ERROR`: Short write | Write message | — |
| `0xA0020600` | `ERROR_IO_ERROR`: Short write | Write stack | — |
| `0xA0020700` | `ERROR_IO_ERROR`: Flush failed | Flush stream | — |
| `0x00020800` | `SUCCESS`: Event written and flushed | Complete output | — |

### ledj_log_async_start

Initialize one worker. Queue capacity includes an event being delivered. The total copied bytes per event must fit its text slot. The worker holds the input configuration and caller byte storage until release; do not change the configuration or use the reserved storage on any producer or sink. On unsuccessful start, successfully acquired resources are released when possible; call free after any reported cleanup failure before reusing the storage.

```c
CATALYST_RESULT ledj_log_async_start(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT_ROUTER* router, CATALYST_NUINT capacity, CATALYST_BYTE* storage, CATALYST_NUINT storage_size, CATALYST_NUINT text_capacity);
```

**Parameters:**

- `worker`: Fresh or fully released worker storage.  
- `router`: Stable initialized event router, borrowed.  
- `capacity`: Maximum outstanding events, including an in-flight event.  
- `storage`: Borrowed byte array, or null with zero text capacity.  
- `storage_size`: Writable byte extent.  
- `text_capacity`: Maximum combined size of the five copied spans per event in bytes.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81030102` | `ERROR_INVALID_ARGUMENT`: Event capacity is zero | Check capacity | Argument 2 |
| `0x90030200` | `ERROR_BUFFER_OVERFLOW`: Text storage too small | Check extent | — |
| `0xSS0303DD` | Core failure preserved | Allocate queue | Core detail |
| `0xSS0304DD` | Core failure preserved | Create monitor | Core detail |
| `0xSS0305DD` | Core failure preserved | Capture process | Core detail |
| `0xSS0306DD` | Core failure preserved | Create thread | Core detail |
| `0xSS0307DD` | Core failure preserved | Start thread | Core detail |
| `0x00030800` | `SUCCESS`: Worker started | Complete startup | — |
| `0xSS030ADD` | Core cleanup failure | Release thread | Core detail |
| `0xSS030BDD` | Core cleanup failure | Release process | Core detail |
| `0xSS030CDD` | Core cleanup failure | Release monitor | Core detail |
| `0xSS030DDD` | Core cleanup failure | Release FIFO | Core detail |

### ledj_log_async_submit

Admit and copy an event into the FIFO. Does not wait for space; an overflowing submission does not displace older events. Callback delivery runs without the queue lock, so a sink may submit another event to the same worker if room is available. Concurrent producer order is defined by successful admission under the monitor, not call start time. No event is emitted automatically. Sinks cannot retain a span after returning.

```c
CATALYST_RESULT ledj_log_async_submit(LEDJLIB_LOG_ASYNC* worker, const LEDJLIB_LOG_EVENT* event);
```

**Parameters:**

- `worker`: A successfully started worker with live resources; shutdown may have closed admission.  
- `event`: Readable event, with text borrowed until return. Input text must not overlap reserved worker storage.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x90040100` | `ERROR_BUFFER_OVERFLOW`: Text exceeds per-event capacity | Check admitted span sizes | — |
| `0x830402DD` | `ERROR_MALFORMED_INPUT`: Invalid UTF-8 | Validate event | 1: message; 2: file; 3: method; 4: thread; 5: stack |
| `0x82040300` | `ERROR_INVALID_STATE`: Admission closed | Check admission state | — |
| `0x01040400` | `SUCCESS_NOOP`: Not admitted by policy | Filter event | — |
| `0x90040500` | `ERROR_BUFFER_OVERFLOW`: FIFO full | Reserve entry | — |
| `0x00040600` | `SUCCESS`: Copied and enqueued | Admit event | — |

### ledj_log_async_close

Close admission and wake the worker without waiting. Already admitted events are drained in order. May be called from a sink; repeated calls do not change the outcome.

```c
void ledj_log_async_close(LEDJLIB_LOG_ASYNC* worker);
```

**Parameters:**

- `worker`: A successfully started worker with live resources.

### ledj_log_async_free

Only a non-worker caller may join and release, after calling close and after all producer and close calls have finished. Serialize releases. If native cleanup fails, retry this function before reusing its storage. If an asynchronous wait failed, the worker closes admission and drains any remaining entries, and release reports the wait failure after resources are released.

```c
CATALYST_RESULT ledj_log_async_free(LEDJLIB_LOG_ASYNC* worker);
```

**Parameters:**

- `worker`: A closed and quiescent worker, or cleanup-only storage from a failed start.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS0501DD` | Core failure preserved | Join thread | Core detail |
| `0xSS0502DD` | Core failure preserved | Release thread | Core detail |
| `0xSS0503DD` | Core failure preserved | Release process | Core detail |
| `0xSS0504DD` | Core failure preserved | Release monitor | Core detail |
| `0xSS0505DD` | Core failure preserved | Release FIFO | Core detail |
| `0xSS0506DD` | Core failure preserved | Report worker wait failure after release | Core detail |
| `0x00050700` | `SUCCESS`: Resources released | Complete release | — |
