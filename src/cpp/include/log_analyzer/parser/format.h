#ifndef LOG_ANALYZER_PARSER_FORMAT_H
#define LOG_ANALYZER_PARSER_FORMAT_H

#include <log_analyzer/LogEntry.h>
#include <log_analyzer/LogLevel.h>

#include <string_view>
#include <string>
#include <optional>

namespace log_analyzer {

/// Detected log format enum
enum class LogFormat {
    UNKNOWN,
    SYSLOG,       ///< Jan 15 10:30:45 host app.cpp INFO User logged in
    JSON,         ///< {"timestamp":"...","level":"...","message":"..."}
    NGINX,        ///< 192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] "GET /api/users HTTP/1.1" 200 1234
    APACHE,       ///< 192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] "GET /api/users HTTP/1.1" 200 1234 "Mozilla/5.0"
    PLAIN         ///< Free-form text line
};

/// Detect the format of a raw log line
/// Complexity: 1 (single dispatch, no nested conditionals)
[[nodiscard]] LogFormat detectFormat(std::string_view rawLine) noexcept;

/// Extract fields from a raw log line based on its detected format
/// @param rawLine    The raw log line text
/// @param format     The detected format (from detectFormat)
/// @param fields     Output: parsed key-value field map (populated by format)
/// @return           True if parsing succeeded, false otherwise
/// Complexity: 2 (format-specific extraction, but each branch is simple)
[[nodiscard]] bool extractFields(
    std::string_view rawLine,
    LogFormat format,
    std::string_view source_file,
    std::string_view service_name,
    std::string_view hostname,
    std::string raw_level,       // changed from string_view& to string (by value)
    uint64_t& timestamp_ns,
    std::string& message
) noexcept;

/// Normalize raw parsed fields into a canonical LogEntry
/// @param fields     Populated field values from extractFields
/// @param level      Raw log level string (e.g. "INFO", "ERROR")
/// @return           LogEntry with all mandatory fields set
/// Complexity: 1 (simple field mapping with defaults)
LogEntry normalizeLogEntry(
    std::string_view source_file,
    std::string_view service_name,
    std::string_view hostname,
    uint64_t timestamp_ns,
    std::string_view raw_level,
    std::string_view message
) noexcept;

}  // namespace log_analyzer

#endif  // LOG_ANALYZER_PARSER_FORMAT_H