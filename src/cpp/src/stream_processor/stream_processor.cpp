#include "stream_processor.h"

#include "kafka/kafka_producer.h"

#include <chrono>
#include <condition_variable>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace log_analyzer {

// Helper: extract a JSON string field value
static std::string extract_json_string(const std::string& line, std::string_view key) {
    std::string target = "\"" + std::string(key) + "\":\"";
    auto pos = line.find(target);
    if (pos == std::string::npos) return {};
    pos += target.size();
    auto end = line.find('"', pos);
    if (end == std::string::npos) return {};
    return line.substr(pos, end - pos);
}

StreamProcessor::StreamProcessor(KafkaConsumer& consumer, InMemoryIndex& index)
    : consumer_(consumer), index_(index) {}

StreamProcessor::~StreamProcessor() {
    stop();
}

void StreamProcessor::start() {
    running_ = true;
    // Launch processing thread
    // (in a full implementation, this would be a jthread or detachable thread)
    // For now, process messages in this thread with a simple loop
    while (running_.load()) {
        // Consume a message from Kafka with timeout
        std::string raw_message = consumer_.consume(1000);  // 1s timeout
        
        if (!raw_message.empty()) {
            // Process the message
            if (process_message(raw_message)) {
                // Successfully processed — increment entry count
                entry_count_.store(entry_count_.load() + 1);
            }
        }
        
        // Simple backpressure check
        if (entry_count_.load() >= max_entries_) {
            std::cerr << "[stream_processor] Backpressure: entry count "
                      << entry_count_.load() << " >= max " << max_entries_ << std::endl;
            // Sleep briefly to allow index to process
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}

void StreamProcessor::stop() {
    running_.store(false);
}

bool StreamProcessor::is_running() const {
    return running_.load();
}

bool StreamProcessor::process_message(const std::string& raw_message) {
    // Parse the JSON raw message into a LogEntry
    // Expected JSON: {"timestamp":"...","log_level":"...","source_file":"...",
    //                 "service_name":"...","hostname":"...","message":"...","raw_log_level":"..."}
    
    if (raw_message.empty() || raw_message == " ") {
        return false;
    }
    
    // Check if it looks like JSON (starts with '{')
    if (raw_message[0] != '{') {
        handle_parse_error("Expected JSON message, got: " + raw_message.substr(0, 50));
        return false;
    }
    
    // Parse JSON fields
    std::string timestamp_str = extract_json_string(raw_message, "timestamp");
    std::string log_level = extract_json_string(raw_message, "log_level");
    std::string source_file = extract_json_string(raw_message, "source_file");
    std::string service_name = extract_json_string(raw_message, "service_name");
    std::string hostname = extract_json_string(raw_message, "hostname");
    std::string message = extract_json_string(raw_message, "message");
    std::string raw_log_level = extract_json_string(raw_message, "raw_log_level");
    
    // If raw_log_level missing, fall back to log_level
    if (raw_log_level.empty()) {
        raw_log_level = log_level;
    }
    
    uint64_t timestamp_ns = 0;
    if (!timestamp_str.empty()) {
        try {
            timestamp_ns = std::stoull(timestamp_str);
        } catch (...) {
            timestamp_ns = 0;
        }
    }
    
    // Validate required fields
    if (source_file.empty() || message.empty()) {
        handle_parse_error("Missing required fields (source_file or message) in: " + raw_message.substr(0, 50));
        return false;
    }
    
    // Create immutable LogEntry
    LogEntry entry = LogEntry::CreateFromRaw(
        timestamp_ns,
        raw_log_level,
        source_file,
        service_name,
        hostname,
        message);
    
    if (!entry.IsValid()) {
        handle_parse_error("Invalid LogEntry created from: " + raw_message.substr(0, 50));
        return false;
    }
    
    // Enrich the entry (hostname resolution, service tagging)
    enrich_entry(entry);
    
    // Write to InMemoryIndex
    index_.Insert(entry);
    
    return true;
}

void StreamProcessor::enrich_entry(LogEntry& entry) {
    // Apply enrichment: hostname resolution, service tagging
    // This is a placeholder — real implementation would:
    // - Resolve hostname from IP or service metadata
    // - Tag the entry with service-related metadata
    // - Example: entry.SetHostname("resolved-hostname");
    (void)entry;  // Suppress unused parameter warning
}

void StreamProcessor::handle_parse_error(const std::string& error) {
    std::cerr << "[stream_processor] Parse error: " << error << std::endl;
    // Log and skip — never crash
}

}  // namespace log_analyzer
