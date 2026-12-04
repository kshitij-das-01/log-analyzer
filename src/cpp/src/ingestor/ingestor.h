#ifndef LOG_ANALYZER_INGESTOR_H
#define LOG_ANALYZER_INGESTOR_H

#include <log_analyzer/LogEntry.h>
#include <log_analyzer/LogLevel.h>

#include <string>
#include <string_view>
#include <vector>
#include <optional>

namespace log_analyzer {

/// Kafka producer wrapper (pybind11-exposed class)
class KafkaProducer;

/// C++ Ingestor — reads raw log files, normalizes into LogEntry, publishes to Kafka
class Ingestor {
public:
    /// Construct with reference to Kafka producer (already initialized by bindings)
    explicit Ingestor(KafkaProducer& producer);

    /// ingestFile — read a log file line-by-line, parse + normalize, publish each valid entry
    /// @param logPath Absolute or relative path to the log file
    /// @return { success, entries_loaded, errors } struct
    struct Result {
        bool success = true;
        size_t entries_loaded = 0;
        size_t errors = 0;
    };

    /// Public ingestion entry point
    /// @param logPath Path to syslog-format log file
    /// @param kafkaTopic Kafka topic to publish to (default: "raw_logs_topic")
    Result ingestFile(const std::string& logPath,
                      const std::string& kafkaTopic = "raw_logs_topic");

private:
    KafkaProducer& producer_;

    /// Parse a single raw line into an optional LogEntry
    /// @param rawLine The raw line text
    /// @return optional LogEntry if parsing succeeded, nullopt otherwise
    std::optional<LogEntry> tryParseLine(std::string_view rawLine);

    /// Publish a LogEntry to Kafka as a JSON-serialized message
    /// @param entry The entry to publish
    /// @param topic Kafka topic name
    /// @return true if produce succeeded
    bool publishEntry(const LogEntry& entry, const std::string& topic);

    /// Accumulate per-file statistics and log errors (non-throwing)
    /// @param line The raw line that failed
    /// @param errorDescr Human-readable error description
    void logError(std::string_view line, std::string_view errorDescr);
};

}  // namespace log_analyzer

#endif  // LOG_ANALYZER_INGESTOR_H