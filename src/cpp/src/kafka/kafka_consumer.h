#pragma once

#include <string>
#include <vector>
#include <memory>
#include <rdkafkacpp.h>

class KafkaConsumer {
public:
    explicit KafkaConsumer(const std::string& brokers, const std::string& group_id);
    virtual ~KafkaConsumer();

    // Subscribe to topics
    virtual bool subscribe(const std::vector<std::string>& topics);

    // Consume a message with timeout (ms)
    virtual std::string consume(int timeout_ms);

    // Commit offsets
    virtual bool commit();

    // Unsubscribe from all topics
    virtual void unsubscribe();

    // Check if connected
    virtual bool is_connected() const;

private:
    // Rebalance callback
    static void rebalance_cb(RdKafka::KafkaConsumer* consumer,
                             std::vector<RdKafka::TopicPartition*>& partitions,
                             void* opaque);

    // Internal consumer instance
    std::unique_ptr<RdKafka::KafkaConsumer> consumer_;
    std::string brokers_;
    std::string group_id_;
};
