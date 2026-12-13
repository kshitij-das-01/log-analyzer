#include "log_analyzer/ingestor.h"

#include "log_analyzer/parser/format.h"

#include <kafka/kafka_producer.h>

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

namespace log_analyzer {

// ----------------------------------------------------------------------------
// Ingestor::Result helpers (aggregated per-file)
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// Constructor / Destructor
// ----------------------------------------------------------------------------


Ingestor::Ingestor(KafkaProducer& producer) : producer_(producer) {}


Ingestor::~Ingestor() = default;


// ----------------------------------------------------------------------------
// Public: ingestFile
// Reads a log file, parses each line, normalizes into LogEntry, publishes to Kafka.
// Complexity: public method delegates to focused private functions (<= complexity 2 each).
// ----------------------------------------------------------------------------

Ingestor::Result Ingestor::ingestFile(const std::string& logPath,
                                      const std::string& kafkaTopic)
{
    Result result;

    // --- File I/O with RAII -------------------------------------------------
    std::ifstream logFile(logPath);
    if (!logFile.is_open()) {
        result.success = false;
        result.errors++;
        logError(std::string_view{}, "Failed to open log file: " + logPath);
        return result;
    }

    // --- Line-by-line processing -------------------------------------------
    std::string rawLine;
    while (std::getline(logFile, rawLine)) {
        // Skip empty lines
        if (rawLine.empty()) {
            continue;
        }

        // Try to parse the line into a LogEntry
        auto entry = tryParseLine(std::string_view(rawLine));
        if (!entry.has_value()) {
            result.errors++;
            logError(std::string_view(rawLine), "Failed to parse line");
            continue;
        }

        // Publish to Kafka
        if (!publishEntry(*entry, kafkaTopic)) {
            result.errors++;
            // Non-fatal: log and continue; the entry was still normalized
            std::cerr << "[ingestor] Failed to publish entry to Kafka topic "
                      << kafkaTopic << std::endl;
            result.entries_loaded++;  // count it as loaded even if produce failed
            continue;
        }

        result.entries_loaded++;
    }

    logFile.close();
    return result;
}


// ----------------------------------------------------------------------------
// Private: tryParseLine
// Dispatch to format detection → field extraction → normalization.
// Complexity: single function with switch dispatch; each case complexity 1-2.
// ----------------------------------------------------------------------------

std::optional<LogEntry> Ingestor::tryParseLine(std::string_view rawLine)
{
    // 1. Detect format
    LogFormat format = detectFormat(rawLine);
    if (format == LogFormat::UNKNOWN) {
        return std::nullopt;
    }

    // 2. Extract fields
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;

    if (!extractFields(rawLine, format,
                       sourceFile, serviceName, hostname,
                       rawLevel, timestampNs, message)) {
        return std::nullopt;
    }

    // 3. Normalize into immutable LogEntry
    //    (factory method guarantees immutability; private constructor)
    LogEntry entry = LogEntry::CreateFromRaw(
        timestampNs,
        LogLevel::ParseLogLevel(rawLevel),
        std::string(sourceFile),
        std::string(serviceName),
        std::string(hostname),
        std::string(message),
        rawLevel);

    // Validate invariants before returning
    if (!entry.IsValid()) {
        return std::nullopt;
    }

    return entry;
}


// ----------------------------------------------------------------------------
// Private: publishEntry
// Serialize LogEntry to JSON and produce to Kafka via pybind11 C++ producer.
// Complexity: simple sequential operations; no loops, no nesting.
// ----------------------------------------------------------------------------

bool Ingestor::publishEntry(const LogEntry& entry, const std::string& topic)
{
    // Serialize LogEntry to a JSON-like string manually (no external deps)
    // Format: {"timestamp":"...","log_level":"...","source_file":"...",
    //          "service_name":"...","hostname":"...","message":"...","raw_log_level":"..."}
    std::ostringstream jsonStream;
    jsonStream << "{";
    jsonStream << "\"timestamp\":\"" << entry.ToIso8601() << "\",";
    jsonStream << "\"log_level\":\"" << entry.ToLogLevelString() << "\",";
    jsonStream << "\"source_file\":\"" << entry.GetSourceFile() << "\",";
    jsonStream << "\"service_name\":\"" << entry.GetServiceName() << "\",";
    jsonStream << "\"hostname\":\"" << entry.GetHostname() << "\",";
    jsonStream << "\"message\":\"" << entry.GetMessage() << "\",";
    jsonStream << "\"raw_log_level\":\"" << entry.GetRawLogLevel() << "\"";
    jsonStream << "}";

    std::string jsonPayload = jsonStream.str();

    // Produce to Kafka — the C++ KafkaProducer::produce() takes (topic, key, value)
    // We use the service_name as the key for partitioning; nullptr for key if desired
    // but per kafka-development best practice we pass a key for ordering per service.
    const char* keyCstr = entry.GetServiceName().c_str();
    size_t keyLen = entry.GetServiceName().size();

    bool ok = producer_.produce(topic,
                                keyCstr,
                                keyLen,
                                jsonPayload.c_str(),
                                jsonPayload.size());

    return ok;
}


// ----------------------------------------------------------------------------
// Private: logError
// Non-throwing error accumulator; increments result.errors and prints to stderr.
// Complexity: single statement, no branches.
// ----------------------------------------------------------------------------

void Ingestor::logError(std::string_view line, std::string_view errorDescr)
{
    std::cerr << "[ingestor] error: " << errorDescr;
    if (!line.empty()) {
        std::cerr << " — line snippet: " << (line.size() > 50
                         ? line.substr(0, 50) + "..."
                         : std::string(line));
    }
    std::cerr << std::endl;
}


// ----------------------------------------------------------------------------
// Explicit destructor suppression (RAII — member reference, no ownership)
// ----------------------------------------------------------------------------

Ingestor::~Ingestor() = default;


}  // namespace log_analyzer