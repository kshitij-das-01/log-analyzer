# Log Analyzer — Phase Completion Plan

**Goal:** Complete all 4 phases (1-4) and skip PR to develop.
**Branch:** `feature/kafka-pipeline-and-frontend-hardening` (off `develop`)
**Date:** Wed Dec 30 2026

---

## Current Status Assessment

### ✅ Phase 1: Stabilize & Verify — COMPLETE
| Item | Status | Evidence |
|------|--------|----------|
| CMakeLists.txt fixes (include paths, librdkafka++ linking) | ✅ Done | Committed in `715fb34` |
| ESLint config (`.eslintrc.json` replaces `.cjs`) | ✅ Done | Committed in `715fb34` |
| `.bak` files cleaned | ✅ Done | Committed in `715fb34` |
| C++ build succeeds | ✅ Done | `make` builds all targets |
| 46/46 C++ tests pass | ✅ Done | All 5 test suites pass |
| Frontend `type-check`, `build`, `lint` pass | ✅ Done | Verified via `npm run` |

### ✅ Phase 2: C++ Parser & StreamProcessor — COMPLETE
| Item | Status | Evidence |
|------|--------|----------|
| SYSLOG timestamp parsing (month→number, epoch ns) | ✅ Done | `format.cpp` |
| Format detection (JSON/Nginx/Apache/Syslog/Plain) | ✅ Done | `detectFormat` fixes |
| `extractFields` fixes (`std::string&` outputs, multi-word message) | ✅ Done | `format.cpp` |
| StreamProcessor `process_message` JSON→LogEntry→InMemoryIndex | ✅ Done | `stream_processor.cpp` |
| 3 StreamProcessor tests pass | ✅ Done | `ProcessJsonMessage`, `ProcessInvalidJsonRejected`, `ProcessMessageWithRawLogLevelFallback` |
| 46/46 C++ tests pass | ✅ Done | Verified |

### ⚠️ Phase 2: Python `populate_from_log_files` via C++ Bindings — PARTIAL
| Item | Status | Issue |
|------|--------|-------|
| `cpp_bindings.py`: wrapper functions added | ✅ Done | `populate_from_log_files`, `index_size`, `has_real_bindings`, `reload_bindings` |
| `index_service.py`: uses C++ bindings first, falls back to CLI script | ✅ Done | Logic implemented |
| **Bindings auto-loading** | ❌ BROKEN | `_try_load_real_bindings()` sometimes returns `_has_real_bindings=False` |
| **Path resolution** | ❌ BROKEN | `os.path.abspath(log_dir)` resolves relative to CWD (`src/python/`), not project root |
| `initialize` endpoint | ❌ FAILS | Returns `{"success": false}` because `populate_from_log_files` can't find `sample-data/logs` |

### ⚠️ Phase 3: Python API Hardening — PARTIAL
| Item | Status | Issue |
|------|--------|-------|
| CORS tightened (`allow_origins=["*"]` → configurable via `CORS_ORIGINS` env var) | ✅ Done | `main.py` |
| `load_data` updated to attempt C++ `reload_index` via bindings | ✅ Done | `index_service.py` |
| Exception handling (try/except with status reporting) | ✅ Done | `index_service.py` |
| **End-to-end initialize→populate→query flow** | ❌ BLOCKED | Path resolution bug in Phase 2 prevents population |

### ⚠️ Phase 4: Frontend Polish — PARTIAL
| Item | Status | Issue |
|------|--------|-------|
| `useLogQuery` hook wired to `logApi.fetchLogs()` → `/api/logs/stream` | ✅ Done | `useLogQuery.ts` |
| Vite proxy: `/api` → `http://localhost:8000` | ✅ Done | `vite.config.ts` |
| `MetricsDashboard` fetches `/api/dashboard/metrics` | ✅ Done | `MetricsDashboard.tsx` |
| All frontend checks pass (`type-check`, `build`, `lint`) | ✅ Done | Verified |
| **Frontend displays real data** | ❌ BLOCKED | API can't populate index due to path bug |

---

## Remaining Work — 3 Items

### Item 1: Fix Path Resolution in Python Bindings Wrapper
**File:** `src/python/src/log_analyzer_api/bindings/cpp_bindings.py` — line 148

**Problem:** `os.path.abspath(log_dir)` resolves relative to the Python process CWD. When uvicorn runs from `src/python/`, `sample-data/logs` doesn't exist there. The actual logs are at the project root: `sample-data/logs`.

**Fix:** Resolve `log_dir` relative to the project root (3 levels up from `src/python/src/log_analyzer_api/bindings/`).

```python
# Current (broken):
abs_dir = os.path.abspath(log_dir)

# Fixed: resolve relative to project root if not absolute
if not os.path.isabs(log_dir):
    project_root = os.path.dirname(
        os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    )
    abs_dir = os.path.join(project_root, log_dir)
else:
    abs_dir = log_dir
```

**Also fix in `index_service.py`:** The subprocess fallback at line 313 uses `"./scripts/ingest_sample_data"` which also needs project-root-relative resolution.

**Verification:**
- `curl http://localhost:8000/api/system/initialize?log_directory=sample-data/logs` → `{"success": true, "entries_loaded": 21, ...}`
- `curl http://localhost:8000/api/system/status` → `is_initialized: true, index_size: 21`

---

### Item 2: Fix Bindings Auto-Loading Reliability
**File:** `src/python/src/log_analyzer_api/bindings/cpp_bindings.py` — `_try_load_real_bindings()`

**Problem:** The function builds `search_paths` but never uses the `pattern` variable in `find_spec()`. `find_spec("log_analyzer_bindings")` searches all of sys.path, which may or may not include the build dir depending on import order. When imported directly (not via main.py), PYTHONPATH may not be set.

**Fix:** Make `find_spec` use the specific path instead of searching all of sys.path. Add the build directory to sys.path explicitly before calling `find_spec`:

```python
for pattern in search_paths:
    try:
        # Extract directory from pattern
        search_dir = pattern.rsplit("/", 1)[0] if "/" in pattern else pattern
        if search_dir not in sys.path:
            sys.path.insert(0, search_dir)
        spec = importlib.util.find_spec("log_analyzer_bindings")
        ...
```

**Verification:**
- Import `cpp_bindings` directly → `has_real_bindings()` returns `True`
- Import via `main.py` → `has_real_bindings()` returns `True` (already works)

---

### Item 3: End-to-End Verification of All 4 Phases
**Steps:**

1. **Rebuild C++ shared library** (if any C++ changes were made):
   ```bash
   cd src/cpp/build && make -j$(sysctl -n hw.ncpu)
   ```

2. **Start FastAPI server:**
   ```bash
   cd src/python && PYTHONPATH="../cpp/build" python3 -m uvicorn log_analyzer_api.main:app --host 0.0.0.0 --port 8000
   ```

3. **Test all API endpoints:**
   ```bash
   curl http://localhost:8000/api/system/status
   curl http://localhost:8000/api/system/initialize?log_directory=sample-data/logs
   curl http://localhost:8000/api/system/status
   curl "http://localhost:8000/api/logs/stream?limit=5"
   curl "http://localhost:8000/api/dashboard/metrics?time_range=1h"
   curl -X POST http://localhost:8000/api/system/persist?export_path=logs_export.json
   curl -X POST http://localhost:8000/api/system/load?import_path=logs_export.json
   ```

4. **Verify frontend can reach backend through Vite proxy:**
   ```bash
   curl "http://localhost:5173/api/system/status"
   ```

5. **Run all checks:**
   ```bash
   # C++
   cd src/cpp/build && ./log_analyzer_tests

   # Frontend
   cd web_app && npm run type-check && npm run build && npm run lint
   ```

---

## Acceptance Criteria for "Goal Complete"

| Criterion | Verification Method |
|-----------|-------------------|
| 46/46 C++ tests pass | `./log_analyzer_tests` → `[ PASSED ] 46 tests` |
| C++ shared library builds | `make log_analyzer_bindings` → no errors |
| Python bindings load reliably | `cpp_bindings.has_real_bindings()` → `True` |
| `populate_from_log_files` loads 21 entries | `curl /api/system/initialize` → `entries_loaded: 21` |
| `load_data` works via C++ bindings | `curl /api/system/load` → `success: true` |
| API returns real log data | `curl /api/logs/stream` → non-empty logs with real fields |
| Dashboard metrics return aggregated data | `curl /api/dashboard/metrics` → `total_logs > 0`, `levels` populated |
| Frontend type-check passes | `npm run type-check` → no errors |
| Frontend build passes | `npm run build` → builds successfully |
| Frontend lint passes | `npm run lint` → no errors |
| Vite proxy forwards to backend | `curl localhost:5173/api/system/status` → 200 OK |

---

## Estimated Effort

| Item | Effort |
|------|--------|
| Fix path resolution | ~30 min |
| Fix bindings auto-loading | ~30 min |
| End-to-end verification | ~30 min |
| **Total** | **~1.5 hours** |