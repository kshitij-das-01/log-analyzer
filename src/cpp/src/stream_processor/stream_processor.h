#pragma once

#include "log_analyzer/InMemoryIndex.h"
#include "kafka/kafka_consumer.h"
#include "log_analyzer/LogEntry.h"

#include <string>
#include <mutex>
#include <atomic>

namespace log_analyzer {

/// Stream Processor — consumes Kafka messages, enriches, writes to InMemoryIndex
class StreamProcessor {
public:
    /// Construct with Kafka consumer and InMemoryIndex
    StreamProcessor(KafkaConsumer& consumer, InMemoryIndex& index);

    /// Destructor — stops the processing thread
    ~StreamProcessor();

    /// Start processing messages from Kafka (blocking until stop())
    void start();

    /// Stop the processing thread
    void stop();

    /// Check if the processor is running
    bool is_running() const;

    /// Process a single Kafka message (public for testing)
    /// @param raw_message Raw Kafka message value (JSON string)
    /// @return true if successfully processed and indexed, false otherwise
    bool process_message(const std::string& raw_message);

private:
    /// Enrich a LogEntry with hostname and service tagging
    /// @param entry LogEntry to enrich
    void enrich_entry(LogEntry& entry);

    /// Handle parse errors — log and skip, never crash
    /// @param error Descriptive error message
    void handle_parse_error(const std::string& error);

    /// Kafka consumer reference
    KafkaConsumer& consumer_;

    /// InMemoryIndex reference
    InMemoryIndex& index_;

    /// Atomic flag for running state
    std::atomic<bool> running_{false};

    /// Mutex for thread-safe operations
    std::mutex mutex_;

    /// Maximum number of entries before backpressure triggers
    std::size_t max_entries_{10000};

    /// Current entry count (approximate) for backpressure
    std::atomic<std::size_t> entry_count_{0};
};

} // namespace log_analyzer
