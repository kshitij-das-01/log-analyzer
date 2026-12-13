# Plan: Phases 1–4 Consolidated (Kafka Pipeline + API Hardening + Frontend Polish)

**Branch**: `feature/kafka-pipeline-and-frontend-hardening` (off `develop`)
**Target**: Single PR to `develop`
**Standards**: AGENTS.md (complexity ≤ 6, no bypasses, RAII, strict enums, timezone-aware datetimes, specific exception handling, GIL management, lookup maps)
**Status**: Planned — not yet implemented

---

## Context

PR #11 (`feature/refactor-folder-structure`) merged into `develop` completed:
- C++ folder structure consolidation (no duplicate headers/sources)
- `bindings.cpp` duplicates removed (no bogus destructor, one definition per function)
- Python `LogLevel` → strict `StrEnum`, duplicate `LogsResponse` removed
- React Phase E frontend built from scratch (all `src/` dirs now have real files)
- Frontend: `type-check` and `build` pass

### Remaining known issues
- C++ build not yet verified after the include-path refactor
- ESLint config (`.eslintrc.cjs` CommonJS under ESM tooling) — lint doesn't pass cleanly
- `logs.py.bak` / `schemas.py.bak` backup files still present
- Kafka pipeline not end-to-end: Ingestor doesn't publish to Kafka; Stream Processor doesn't consume; timestamps all `0`
- Python `populate_from_log_files` returns 0 entries; relies on C++ CLI subprocess

---

## Phase 1: Stabilize & Verify

### Objective
Verify the C++ refactor compiles cleanly, fix the ESLint configuration, and remove leftover backup files.

### Plan (specific deliverables)

#### 1.1 C++ build verification
- Command: `cd src/cpp && mkdir -p build && cd build && cmake .. && make`
- Command: `ctest --output-on-failure` (expect 28/28 GoogleTest tests passing)
- Files affected: `src/cpp/src/bindings/bindings.cpp`, `src/cpp/src/parser/format.cpp`, `src/cpp/src/ingestor/ingestor.cpp` (include path changes already made)

#### 1.2 ESLint configuration fix
- Problem: `web_app/.eslintrc.cjs` uses CommonJS (`module`/`__dirname`) but Vite processes config as ESM → `no-undef` errors
- Fix: Convert to ESM `export default` or rename to `.eslintrc.js`
- File: `web_app/.eslintrc.cjs`

#### 1.3 Remove backup files
- Delete `src/python/src/log_analyzer_api/api/routes/logs.py.bak`
- Delete `src/python/src/log_analyzer_api/schemas.py.bak`

### Tests to run
- C++: `ctest` → 28/28 pass
- Frontend: `npm run type-check` (0 errors), `npm run build` (success), `npm run lint` (0 errors)

### Definition of Done
- C++ build succeeds with no warnings/errors
- All 28 tests pass
- `npm run type-check`, `build`, `lint` all pass
- `.bak` files removed

---

## Phase 2: Real Kafka Data Pipeline

### Objective
Wire the end-to-end architecture: **Ingestor → Kafka → Stream Processor → In-Memory Index**. Implement real timestamp parsing so time-range queries work.

### Plan (specific deliverables)

#### 2.1 C++ Ingestor → Kafka producer
- Wire `Ingestor::publishEntry()` to actually produce parsed `LogEntry` JSON to Kafka topic `raw_logs_topic`
- File: `src/cpp/src/ingestor/ingestor.cpp` (method `publishEntry`)
- Use `KafkaProducer::produce(topic, key, keyLen, value, valueLen)` with `service_name` as partition key

#### 2.2 C++ Stream Processor → Kafka consumer → InMemoryIndex
- Wire `StreamProcessor` to consume from `raw_logs_topic`, parse JSON into `LogEntry`, insert into `InMemoryIndex`
- Files: `src/cpp/src/stream_processor/stream_processor.cpp`, `src/cpp/include/log_analyzer/stream_processor/stream_processor.h` (verify path after refactor)
- Handle parse errors: log-and-skip, never crash
- Backpressure when InMemoryIndex approaches memory limits

#### 2.3 Real timestamp parsing
- Implement syslog timestamp parsing: `Jan 15 10:30:45` → epoch nanoseconds (uint64_t)
- File: `src/cpp/src/parser/format.cpp` (function `extractFields`, SYSLOG case)
- Currently all timestamps are `0`; this enables actual time-range queries

#### 2.4 Python `populate_from_log_files` via bindings
- Replace `subprocess.run(['./scripts/ingest_sample_data', ...])` with direct C++ binding calls
- File: `src/python/src/log_analyzer_api/services/index_service.py` (function `populate_from_log_files`)
- Remove hardcoded absolute `cwd` path

### Tests to write
- C++ GoogleTest: Kafka produce/consume round-trip test
- C++ GoogleTest: Timestamp parsing test (syslog format → epoch ns)
- C++ GoogleTest: Stream processor consume → insert path test
- Python: Test `populate_from_log_files` loads entries via bindings (not CLI subprocess)

### Definition of Done
- Ingestor publishes parsed entries to Kafka
- Stream Processor consumes and indexes them
- Timestamps are non-zero and correct for syslog format
- Python `populate_from_log_files` works without CLI subprocess
- All new C++ tests pass; existing 28 tests still pass

---

## Phase 3: Python API Hardening

### Objective
Fix persistence round-trip, add specific exception handling, tighten CORS.

### Plan (specific deliverables)

#### 3.1 `load_data` actually reloads into C++
- Currently reads JSON and returns status but never inserts into `InMemoryIndex`
- File: `src/python/src/log_analyzer_api/services/index_service.py` (function `load_data`)
- Insert each entry into C++ index via `cpp_bindings.populate_from_log_files` or direct insert binding

#### 3.2 Specific exception handling
- `query_logs_full` and `query_logs_search` currently swallow all exceptions and return `[]` silently
- File: `src/python/src/log_analyzer_api/services/index_service.py`
- Add logging; map C++ binding errors to appropriate HTTP status codes (e.g., 503 for binding failures)

#### 3.3 CORS tightening
- `main.py`: `allow_origins=["*"]` → restrict to configured origins (env var or config)
- File: `src/python/src/log_analyzer_api/main.py`

### Tests to write
- Python: `load_data` round-trip test (persist → load → verify entries in index)
- Python: Exception handling test (simulate binding failure → correct HTTP status)
- Python: CORS origin test

### Definition of Done
- `load_data` inserts entries into C++ InMemoryIndex
- Errors are logged and mapped to HTTP status codes (no silent `[]` fallbacks)
- CORS restricted from wildcard

---

## Phase 4: Frontend Polish

### Objective
Fix ESLint, wire React to live backend, add aggregation visualizations.

### Plan (specific deliverables)

#### 4.1 ESLint configuration fix
- Same as Phase 1 item 2 (convert `.eslintrc.cjs` to ESM)

#### 4.2 Wire React to live backend
- `useLogQuery` hook already exists; verify it connects to `http://localhost:8000` via Vite proxy
- File: `web_app/src/hooks/useLogQuery.ts`, `web_app/src/services/logApi.ts`

#### 4.3 Aggregation dashboard visualizations
- Wire `MetricsDashboard` to `/api/logs/aggregate` endpoint
- Add time-series chart (levels over time, services over time)
- File: `web_app/src/components/MetricsDashboard.tsx`, `web_app/src/pages/DashboardPage.tsx`

### Tests
- `npm run type-check` (0 errors)
- `npm run build` (success)
- `npm run lint` (0 errors)
- Manual: navigate Logs ↔ Dashboard; verify data loads from live API

### Definition of Done
- ESLint passes cleanly
- Frontend loads data from live backend
- Aggregation dashboard displays real metrics

---

## Consolidated PR Checklist

Before opening the PR to `develop`:

- [ ] Phase 1: C++ build + 28 tests pass
- [ ] Phase 1: `npm run type-check` / `build` / `lint` all pass
- [ ] Phase 1: `.bak` files removed
- [ ] Phase 2: New Kafka/timestamp tests written and passing
- [ ] Phase 2: Existing 28 C++ tests still pass
- [ ] Phase 2: Python `populate_from_log_files` works via bindings
- [ ] Phase 3: `load_data` round-trip test passes
- [ ] Phase 3: Exception mapping to HTTP status codes works
- [ ] Phase 3: CORS not wildcard
- [ ] Phase 4: ESLint passes
- [ ] Phase 4: Frontend loads from live API
- [ ] All commits follow GITFLOW convention: `<type>(<scope>): <subject>`
- [ ] PR opened: `feature/kafka-pipeline-and-frontend-hardening` → `develop`

---

## Estimated Effort

| Phase | Estimate |
|-------|----------|
| Phase 1 | ~1–2 hours |
| Phase 2 | ~8–12 hours |
| Phase 3 | ~3–4 hours |
| Phase 4 | ~4–6 hours |
| **Total** | **~16–24 hours** |

---

## Standards to Uphold (per AGENTS.md)

| Standard | Applies |
|----------|---------|
| Cyclomatic complexity ≤ 6 per function | C++, Python, TypeScript |
| No complexity bypasses | All |
| Early return / guard clauses | All |
| `LogEntry` immutability after indexing | C++ |
| Time-ordered records within service/host groups | C++ |
| RAII everywhere; no raw `new`/`delete` | C++ |
| GIL management for C++↔Python | pybind11 |
| Pydantic models for all schemas | Python |
| Strict `LogLevel` enum | Python |
| Timezone-aware datetimes only | Python |
| Specific exception handling (C++ errors → HTTP status) | Python |
| Lookup maps instead of long `switch`/`if-else` | TypeScript |

---

## Workflow Per Phase

Each phase follows **plan → tests → implement**:

1. **Plan**: Define exact deliverables and test cases for the phase
2. **Tests**: Write/run tests first (C++ GoogleTest, Python API tests, frontend verification)
3. **Implement**: Write the production code to make tests pass

---

## Next Step

Switch to an implementing agent, then:

1. `git checkout develop && git pull origin develop`
2. `git checkout -b feature/kafka-pipeline-and-frontend-hardening`
3. Work through each phase: plan → tests → implement
4. Commit and open PR to `develop`
