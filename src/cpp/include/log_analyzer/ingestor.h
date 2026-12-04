#ifndef LOG_ANALYZER_INGESTOR_H
#define LOG_ANALYZER_INGESTOR_H

#include <log_analyzer/LogEntry.h>
#include <log_analyzer/LogLevel.h>
#include <log_analyzer/parser/format.h>

#include <string>
#include <string_view>
#include <vector>
#include <optional>

namespace log_analyzer {

/// C++ Ingestor — reads raw log files, normalizes into LogEntry
class Ingestor {
public:
    explicit Ingestor();
    Ingestor(Ingestor&& other) noexcept = default;
    Ingestor(const Ingestor&) = delete;
    Ingestor& operator=(const Ingestor&) = delete;
    ~Ingestor();

    struct Result {
        bool success = true;
        size_t entries_loaded = 0;
        size_t errors = 0;
    };

    Result ingestFile(const std::string& logPath,
                      const std::string& kafkaTopic = "raw_logs_topic");

public:
    std::optional<LogEntry> tryParseLine(std::string_view rawLine);
    LogEntry normalizeLogEntry(
        LogFormat format,
        std::string_view rawLevel,
        std::string_view source_file,
        std::string_view service_name,
        std::string_view hostname,
        uint64_t timestamp_ns,
        std::string_view message
    );
};

} // namespace log_analyzer

#endif  // LOG_ANALYZER_INGESTOR_H
