#include "log_analyzer/parser/format.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace log_analyzer {

// Helper: trim whitespace from both ends of a string_view
static std::string_view trim(std::string_view s) noexcept {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return {};
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Helper: convert string_view to lowercase
static std::string to_lower(std::string_view s) noexcept {
    std::string result;
    result.reserve(s.size());
    for (char c : s) {
        result.push_back(static_cast<char>(std::tolower(
            static_cast<unsigned char>(c))));
    }
    return result;
}

// --- detectFormat ---

// Format detection using simple heuristics (no nested if/else chains):
// 1. JSON: starts with '{'
// 2. Syslog: month abbreviations at start (Jan,Feb,Mar,Apr,May,Jun,Jul,Aug,Sep,Oct,Nov,Dec)
// 3. nginx: contains "[" followed by date pattern "dd/Mon/YYYY:HH:MM:SS"
// 4. Apache: similar to nginx but may have additional fields
// 5. Plain: everything else

[[nodiscard]] LogFormat detectFormat(std::string_view rawLine) noexcept {
    // Empty line → UNKNOWN / PLAIN
    if (rawLine.empty()) {
        return LogFormat::PLAIN;
    }

    auto trimmed = trim(rawLine);

    // JSON: first non-whitespace char is '{'
    if (trimmed[0] == '{') {
        return LogFormat::JSON;
    }

    // Syslog: month abbreviation pattern at start
    // "Jan 15 10:30:45 ..." — check for known month abbreviations
    constexpr std::string_view months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    std::string lower = to_lower(trimmed);
    for (int i = 0; i < 12; ++i) {
        if (lower.substr(0, 3) == months[i]) {
            return LogFormat::SYSLOG;
        }
    }

    // nginx: contains "[" with date pattern "dd/Mon/YYYY:HH:MM:SS"
    auto bracket_pos = rawLine.find('[');
    if (bracket_pos != std::string_view::npos) {
        // Check for nginx date format after the bracket
        // e.g., [15/Jan/2024:10:30:45 +0000]
        auto after_bracket = trim(rawLine.substr(bracket_pos + 1));
        if (after_bracket.size() >= 16 && after_bracket[2] == '/') {
            // Pattern: dd/Mon/YYYY:HH:MM:SS
            // Quick check: positions 2='/', 6=':', 11=':', 16=' '
            if (after_bracket[2] == '/' &&
                after_bracket[6] == ':' &&
                after_bracket[11] == ':') {
                return LogFormat::NGINX;
            }
        }
    }

    // Apache: similar to nginx (same date bracket format)
    // Apache logs typically have the same bracketed date as nginx
    if (bracket_pos != std::string_view::npos) {
        return LogFormat::APACHE;  // Same bracket format as nginx
    }

    // Everything else → PLAIN
    return LogFormat::PLAIN;
}

// --- extractFields ---

[[nodiscard]] bool extractFields(
    std::string_view rawLine,
    LogFormat format,
    std::string_view source_file,
    std::string_view service_name,
    std::string_view hostname,
    std::string_view& raw_level,
    uint64_t& timestamp_ns,
    std::string& message
) noexcept {
    // Default: no valid parsing
    message.clear();
    raw_level.clear();
    timestamp_ns = 0;

    switch (format) {
        case LogFormat::SYSLOG: {
            // Syslog format: "Jan 15 10:30:45 host app.cpp INFO User logged in"
            // Fields: month day time host file level message
            std::istringstream iss(std::string(rawLine));
            std::string month_str, day_str, time_str, host, file, level, msg;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level >> message)) {
                return false;
            }

            // Map month to number for timestamp (simplified: set to middle of year)
            // For now, set timestamp to 0 and let the caller handle it
            // In a full implementation, map month→number and construct full datetime

            raw_level = level;
            source_file = file;
            // service_name extracted from filename without extension (caller responsibility)
            hostname = host;
            return true;
        }

        case LogFormat::JSON: {
            // JSON format: {"timestamp":"...","level":"...","message":"..."}
            // Simple parsing: look for "level" and "message" keys
            std::string line(std::string(rawLine));

            auto find_json_field = [&](std::string_view key) -> std::string_view {
                std::string target(std::string(key) + "\"");
                auto pos = line.find(target);
                if (pos == std::string_view::npos) return {};
                pos += target.size();
                auto end = line.find('"', pos);
                if (end == std::string_view::npos) return {};
                return trim(line.substr(pos, end - pos));
            };

            raw_level = find_json_field("level");
            message = find_json_field("message");

            // source_file and service_name not typically in JSON logs — leave defaults
            return (!raw_level.empty() && !message.empty());
        }

        case LogFormat::NGINX:
        case LogFormat::APACHE: {
            // Combined log format: "192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234"
            // We'll extract a simple message from the request part
            std::istringstream iss(std::string(rawLine));

            std::string host, ident, authuser, protocol;
            std::string date_str, time_str, tz;
            std::string method, path, protocol_http;
            int status = 0, size = 0;

            // Parse: host ident authuser [date] "method path protocol" status size
            if (!(iss >> host >> ident >> authuser)) return false;

            // bracketed date
            char bracket;
            if (!(iss >> bracket >> date_str)) return false;

            // request line (quoted)
            char quote;
            std::string request;
            if (!(iss >> quote >> method >> path >> protocol >> quote)) return false;

            // status and size
            if (!(iss >> status >> size)) return false;

            // Build a simple message from the request
            message = method + " " + path + " returned " + std::to_string(status);
            raw_level = "INFO";  // nginx/apache typically INFO-level access logs
            return true;
        }

        case LogFormat::PLAIN:
        case LogFormat::UNKNOWN: {
            // Free-form text — treat the whole line as the message
            // Try to extract a level from known patterns
            std::string line(std::string(rawLine));

            // Check for "LEVEL: message" pattern
            auto level_pos = line.find(": ");
            if (level_pos != std::string_view::npos) {
                auto potential_level = trim(line.substr(0, level_pos));
                // Check if it looks like a log level
                std::string lower_lv = to_lower(potential_level);
                if (lower_lv == "info" || lower_lv == "debug" ||
                    lower_lv == "warn" || lower_lv == "error" ||
                    lower_lv == "critical" || lower_lv == "fatal") {
                    raw_level = potential_level;
                    message = trim(line.substr(level_pos + 2));
                } else {
                    // Not a recognized level pattern
                    raw_level.clear();
                    message = trim(line);
                }
            } else {
                raw_level.clear();
                message = trim(line);
            }
            return !message.empty();
        }

        default:
            return false;
    }
}

// --- normalizeLogEntry ---

LogEntry normalizeLogEntry(
    std::string_view source_file,
    std::string_view service_name,
    std::string_view hostname,
    uint64_t timestamp_ns,
    std::string_view raw_level,
    std::string_view message
) noexcept {
    // Map raw level string to LogLevel enum
    LogLevel level = LogLevel::INFO;  // default

    // Use LogLevel::ParseLogLevel from the core library
    // This is available because we include LogLevel.h
    level = log_analyzer::LogLevel::ParseLogLevel(raw_level);

    // Use the factory method to create the immutable LogEntry
    return log_analyzer::LogEntry::CreateFromRaw(
        timestamp_ns,
        level,
        std::string(source_file),
        std::string(service_name),
        std::string(hostname),
        std::string(message),
        std::string(raw_level)
    );
}

}  // namespace log_analyzer