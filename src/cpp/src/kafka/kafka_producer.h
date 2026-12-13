#pragma once

#include <string>
#include <memory>
#include <rdkafkacpp.h>

class KafkaProducer {
public:
    explicit KafkaProducer(const std::string& brokers);
    ~KafkaProducer();

    // Produce a message to a Kafka topic
    bool produce(const std::string& topic, const char* key, size_t key_len,
                 const char* value, size_t val_len);

    // Flush all pending messages
    bool flush(int timeout_ms = 5000);

    // Check if connected to brokers
    bool is_connected() const;

private:
    // Delivery report callback
    static void dr_msg_cb(RdKafka::Message& message, void* opaque);

    // Internal producer instance
    std::unique_ptr<RdKafka::Producer> producer_;
    std::string brokers_;
};
