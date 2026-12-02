#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <rdkafkacpp.h>

class KafkaTopicManager {
public:
    explicit KafkaTopicManager(const std::string& brokers);
    ~KafkaTopicManager();

    // Create a topic with specified partitions and replication factor
    bool create_topic(const std::string& topic, int num_partitions = 1, short replication_factor = 1);

    // Delete a topic
    bool delete_topic(const std::string& topic);

    // List all topics
    std::vector<std::string> list_topics(int timeout_ms = 5000);

    // Describe a topic (get metadata)
    std::map<std::string, std::string> describe_topic(const std::string& topic);

    // Check if initialized
    bool is_initialized() const;

private:
    // Internal Admin instance
    std::unique_ptr<RdKafka::Admin> admin_;
    std::string brokers_;
};
