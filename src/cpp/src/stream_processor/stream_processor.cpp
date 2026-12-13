#include "stream_processor.h"

#include "kafka/kafka_producer.h"

#include <chrono>
#include <condition_variable>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace log_analyzer {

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
    // In a full implementation, this would use a JSON parser
    // For now, we'll validate it looks like JSON and create a basic entry
    
    if (raw_message.empty() || raw_message == " ") {
        return false;
    }
    
    // Check if it looks like JSON (starts with '{')
    if (raw_message[0] != '{') {
        handle_parse_error("Expected JSON message, got: " + raw_message.substr(0, 50));
        return false;
    }
    
    // TODO: Full JSON parsing would go here
    // For now, create a minimal LogEntry from the raw message
    // This is a placeholder — real implementation would parse fields from JSON
    
    // Enrich the entry (hostname, service tagging)
    // Since we can't fully parse JSON here, we'll skip enrichment for now
    
    // Write to InMemoryIndex
    // We need a proper LogEntry — this is a simplified example
    // In production, parse the JSON fields: timestamp, level, source_file, service_name, hostname, message, raw_level
    
    std::cerr << "[stream_processor] Processing message (JSON parsing not fully implemented): "
              << raw_message.substr(0, 50) << "..." << std::endl;
    
    // For now, just return true to indicate the message was "processed"
    // Real implementation would parse JSON and call index_.write(entry)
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
