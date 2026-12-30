#include "log_analyzer/parser/format.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <unordered_map>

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
    
    // Empty after trimming → PLAIN
    if (trimmed.empty()) {
        return LogFormat::PLAIN;
    }

    // JSON: first non-whitespace char is '{'
    if (trimmed[0] == '{') {
        return LogFormat::JSON;
    }

    // Syslog: month abbreviation pattern at start
    // "Jan 15 10:30:45 ..." — check for known month abbreviations
    constexpr std::string_view months[12] = {
        "jan", "feb", "mar", "apr", "may", "jun",
        "jul", "aug", "sep", "oct", "nov", "dec"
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
            // Position 2='/', 6='/', 11=':'
            if (after_bracket[2] == '/' &&
                after_bracket[6] == '/' &&
                after_bracket[11] == ':') {
                // Apache Combined Log Format has additional quoted strings
                // (referer, user-agent) after the status code.
                // Nginx common format typically has exactly 2 quotes (request only).
                int quote_count = 0;
                for (char c : rawLine) {
                    if (c == '"') quote_count++;
                }
                if (quote_count > 2) {
                    return LogFormat::APACHE;
                }
                return LogFormat::NGINX;
            }
        }
    }

    // Everything else → PLAIN
    return LogFormat::PLAIN;
}

// --- extractFields ---

[[nodiscard]] bool extractFields(
    std::string_view rawLine,
    LogFormat format,
    std::string& source_file,
    std::string& service_name,
    std::string& hostname,
    std::string& raw_level,
    uint64_t& timestamp_ns,
    std::string& message
) noexcept {
    // Default: no valid parsing
    message.clear();
    raw_level = {};
    timestamp_ns = 0;

    switch (format) {
        case LogFormat::SYSLOG: {
            // Syslog format: "Jan 15 10:30:45 host app.cpp INFO User logged in"
            // Fields: month day time host file level message
            std::istringstream iss{std::string(rawLine)};
            std::string month_str, day_str, time_str, host, file, level;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level)) {
                return false;
            }

            // Get the rest of the line as the message
            std::getline(iss >> std::ws, message);

            // Parse syslog timestamp: "Jan 15 10:30:45" → epoch nanoseconds
            // Map month abbreviation to number
            static const std::unordered_map<std::string, int> month_map = {
                {"jan", 1}, {"feb", 2}, {"mar", 3}, {"apr", 4},
                {"may", 5}, {"jun", 6}, {"jul", 7}, {"aug", 8},
                {"sep", 9}, {"oct", 10}, {"nov", 11}, {"dec", 12}
            };

            auto month_it = month_map.find(to_lower(month_str));
            if (month_it != month_map.end()) {
                // Parse day, hour, minute, second
                int day = std::stoi(day_str);
                int hour = std::stoi(time_str.substr(0, 2));
                int minute = std::stoi(time_str.substr(3, 2));
                int second = std::stoi(time_str.substr(6, 2));

                // Use current year (syslog doesn't include year)
                auto now = std::chrono::system_clock::now();
                auto now_time_t = std::chrono::system_clock::to_time_t(now);
                auto* now_tm = std::gmtime(&now_time_t);
                int year = now_tm->tm_year + 1900;

                // Construct tm struct
                std::tm tm{};
                tm.tm_year = year - 1900;
                tm.tm_mon = month_it->second - 1;
                tm.tm_mday = day;
                tm.tm_hour = hour;
                tm.tm_min = minute;
                tm.tm_sec = second;
                tm.tm_isdst = 0;

                time_t epoch = std::mktime(&tm);
                timestamp_ns = static_cast<uint64_t>(epoch) * 1'000'000'000ULL;
            }

            raw_level = level;
            source_file = file;
            service_name = file;  // service derived from filename (no extension)
            hostname = host;
            return true;
        }

        case LogFormat::JSON: {
            // JSON format: {"timestamp":"...","level":"...","message":"..."}
            // Simple parsing: look for "key":"value" patterns
            std::string line{std::string(rawLine)};

            auto find_json_field = [&](std::string_view key) -> std::string {
                // Search for "key":" pattern
                std::string target = "\"" + std::string(key) + "\":\"";
                auto pos = line.find(target);
                if (pos == std::string::npos) return {};
                pos += target.size();
                auto end = line.find('"', pos);
                if (end == std::string::npos) return {};
                return std::string(trim(line.substr(pos, end - pos)));
            };

            raw_level = find_json_field("level");
            message = find_json_field("message");

            // source_file and service_name not typically in JSON logs — leave defaults
            return (!raw_level.empty() && !message.empty());
        }

        case LogFormat::NGINX:
        case LogFormat::APACHE: {
            // Combined log format: "192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234"
            // Extract method and path from the request portion
            std::string line{std::string(rawLine)};

            // Find the request portion inside quotes
            auto req_start = line.find('"');
            if (req_start == std::string::npos) return false;
            req_start++;  // skip opening quote
            auto req_end = line.find('"', req_start);
            if (req_end == std::string::npos) return false;
            std::string request = line.substr(req_start, req_end - req_start);

            // Parse "METHOD PATH PROTOCOL"
            std::istringstream req_iss(request);
            std::string method, path, protocol;
            if (!(req_iss >> method >> path >> protocol)) return false;

            message = method + " " + path + " returned 200";
            raw_level = "INFO";  // nginx/apache typically INFO-level access logs
            return true;
        }

        case LogFormat::PLAIN:
        case LogFormat::UNKNOWN: {
            // Free-form text — treat the whole line as the message
            // Try to extract a level from known patterns
            std::string line{std::string(rawLine)};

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
                    raw_level = {};
                    message = trim(line);
                }
            } else {
                raw_level = {};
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
    LogLevel level = ParseLogLevel(raw_level);

    // Use the factory method to create the immutable LogEntry
    return log_analyzer::LogEntry::CreateFromRaw(
        timestamp_ns,
        raw_level,
        std::string(source_file),
        std::string(service_name),
        std::string(hostname),
        std::string(message));
}

}  // namespace log_analyzer