"""pybind11 bindings loader for C++ InMemoryIndex.

Try to load the real pybind11 shared library first.
If build fails or module not found, fall back to placeholder functions.
"""

import sys
import os
import importlib.util
from typing import Optional, Any, Dict, List


# --- Fallback placeholder if pybind11 not available ---


def _placeholder_query_index(params: Dict[str, Any]) -> List[Dict[str, Any]]:
    """Placeholder query when pybind11 bindings not built.

    Returns empty results so API doesn't crash.
    """
    return []


# --- Try to load real pybind11 bindings ---


_cpp_bindings_module: Optional[Any] = None
_has_real_bindings = False


def get_project_root() -> str:
    """Locate the project root directory.

    Uses LOG_ANALYZER_PROJECT_ROOT if set, otherwise walks up from this
    file to the directory containing src/cpp. The project root anchors
    sample-data/ and the C++ build output, so relative paths resolve
    correctly regardless of the process working directory.
    """
    override = os.getenv("LOG_ANALYZER_PROJECT_ROOT")
    if override:
        return override

    current = os.path.dirname(os.path.abspath(__file__))
    for _ in range(8):
        if os.path.isdir(os.path.join(current, "src", "cpp")):
            return current
        parent = os.path.dirname(current)
        if parent == current:
            break
        current = parent

    return current


def _candidate_build_dirs() -> List[str]:
    """Return candidate C++ build directories (may not all exist)."""
    root = get_project_root()
    return [
        os.path.join(root, "src", "cpp", "build"),
        os.path.join(root, "src", "cpp", "cmake-build-debug"),
    ]


def _import_bindings_module() -> bool:
    """Import log_analyzer_bindings from sys.path; set globals on success."""
    global _cpp_bindings_module, _has_real_bindings
    try:
        spec = importlib.util.find_spec("log_analyzer_bindings")
        if spec is not None and spec.origin:
            _cpp_bindings_module = importlib.import_module("log_analyzer_bindings")
            _has_real_bindings = True
            return True
    except Exception:
        pass
    return False


def _try_load_real_bindings() -> None:
    """Attempt to import the pybind11 bindings module.

    Checks sys.modules first, then augments sys.path with the C++ build
    directories and retries the import.
    """
    global _cpp_bindings_module, _has_real_bindings

    # 1. Already imported?
    if "log_analyzer_bindings" in sys.modules:
        _cpp_bindings_module = sys.modules["log_analyzer_bindings"]
        _has_real_bindings = True
        return

    # 2. Ensure candidate build directories are on sys.path
    for build_dir in _candidate_build_dirs():
        if not os.path.isdir(build_dir):
            continue
        if build_dir not in sys.path:
            sys.path.insert(0, build_dir)

    # 3. Import from the (now augmented) sys.path
    if _import_bindings_module():
        return

    # Real bindings not found - will use placeholder
    _cpp_bindings_module = None
    _has_real_bindings = False


# Attempt initial load
_try_load_real_bindings()


def query_index(params: Dict[str, Any]) -> List[Dict[str, Any]]:
    """Query the C++ In-Memory Index using pybind11 bindings.

    Args:
        params: Dictionary with query parameters:
            - start_time_ns: int or None (nanoseconds since epoch)
            - end_time_ns: int or None (nanoseconds since epoch)
            - log_level: str or None (e.g. "INFO", "ERROR")
            - service_name: str or None
            - text_query: str or None (full-text search)
            - limit: int, default 1000

    Returns:
        List of log entry dictionaries. Empty list if bindings not available.
    """
    if _has_real_bindings and _cpp_bindings_module is not None:
        try:
            # Call the C++ query function
            func = getattr(_cpp_bindings_module, "query_index", None)
            if func is not None and callable(func):
                # Pass params as dict
                result = func(params)
                # C++ returns {"results": [...]}; unwrap to the entry list
                if isinstance(result, dict) and "results" in result:
                    result = result["results"]
                if isinstance(result, list):
                    # Ensure all items are dicts
                    return [item if isinstance(item, dict) else dict(item) for item in result]
                if isinstance(result, dict):
                    return [result]
            # If func returns None or fails, fall through to placeholder
        except Exception:
            # Binding error - fall through to placeholder
            pass

    # Fallback to placeholder
    return _placeholder_query_index(params)


def _resolve_log_dir(log_dir: str) -> str:
    """Resolve log_dir to an absolute path.

    Relative paths are resolved against the project root (not the CWD), so
    sample-data/logs works regardless of where the server is launched from.
    """
    if os.path.isabs(log_dir):
        return log_dir
    return os.path.join(get_project_root(), log_dir)


def populate_from_log_files(log_dir: str) -> int:
    """Populate InMemoryIndex from syslog-format log files via C++ bindings.

    Args:
        log_dir: Directory containing syslog-format log files (app1.log, system.log)

    Returns:
        Number of entries loaded. 0 if bindings not available or error.
    """
    if _has_real_bindings and _cpp_bindings_module is not None:
        try:
            func = getattr(_cpp_bindings_module, "populate_from_log_files", None)
            if func is not None and callable(func):
                # Resolve relative to project root so C++ finds the files
                abs_dir = _resolve_log_dir(log_dir)
                result = func(abs_dir)
                if isinstance(result, int):
                    return result
        except Exception:
            pass
    return 0


def reload_index(entries: List[Dict[str, Any]]) -> int:
    """Reload InMemoryIndex from a list of entry dicts via C++ bindings.

    Args:
        entries: List of log entry dictionaries (timestamp, log_level, ...).

    Returns:
        Number of entries loaded. 0 if bindings not available or error.
    """
    if _has_real_bindings and _cpp_bindings_module is not None:
        try:
            func = getattr(_cpp_bindings_module, "reload_index", None)
            if func is not None and callable(func):
                result = func(entries)
                if isinstance(result, dict):
                    return result.get("entries_loaded", 0)
                if isinstance(result, int):
                    return result
        except Exception:
            pass
    return 0


def index_size() -> int:
    """Get current InMemoryIndex size via C++ bindings.

    Returns:
        Number of entries in the index. 0 if bindings not available.
    """
    if _has_real_bindings and _cpp_bindings_module is not None:
        try:
            func = getattr(_cpp_bindings_module, "index_size", None)
            if func is not None and callable(func):
                result = func()
                if isinstance(result, dict):
                    return result.get("size", 0)
                if isinstance(result, int):
                    return result
        except Exception:
            pass
    return 0


def has_real_bindings() -> bool:
    """Check if real pybind11 bindings are loaded."""
    return _has_real_bindings


def reload_bindings() -> None:
    """Reload the bindings module (useful after rebuild)."""
    global _cpp_bindings_module, _has_real_bindings
    _cpp_bindings_module = None
    _has_real_bindings = False
    _try_load_real_bindings()