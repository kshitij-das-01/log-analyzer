#include "kafka_topic_manager.h"
#include <rdkafkacpp.h>
#include <iostream>
#include <chrono>
#include <thread>

KafkaTopicManager::KafkaTopicManager(const std::string& brokers) : brokers_(brokers) {
    // Create Admin configuration
    std::string errstr;
    
    // Create Admin configuration
    RdKafka::Conf* admin_conf = RdKafka::Conf::create(RdKafka::Conf::CONF_ADMIN);
    if (!admin_conf) {
        std::cerr << "Failed to create Kafka Admin configuration" << std::endl;
        return;
    }
    
    // Set bootstrap brokers
    if (admin_conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }
    
    // Create Admin instance
    admin_.reset(RdKafka::Admin::create(admin_conf, errstr));
    if (!admin_) {
        std::cerr << "Failed to create Kafka Admin: " << errstr << std::endl;
        return;
    }
    
    // Delete the configuration object
    delete admin_conf;
}

KafkaTopicManager::~KafkaTopicManager() {
    if (admin_) {
        // Wait for any outstanding operations to complete
        admin_->wait_destroy();
    }
}

bool KafkaTopicManager::create_topic(const std::string& topic, int num_partitions, short replication_factor) {
    if (!admin_) return false;
    
    // Create topic specification
    RdKafka::TopicSpecification spec;
    spec.set_name(topic);
    spec.set_num_partitions(num_partitions);
    spec.set_replication_factor(replication_factor);
    
    // Create the topic asynchronously
    RdKafka::ErrorCode err = admin_->create_topic(spec);
    
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to create topic '" << topic << "': " << RdKafka::err2str(err) << std::endl;
        return false;
    }
    
    // Wait for the topic creation to complete
    // In a full implementation, we would use a future and wait for it
    return true;
}

bool KafkaTopicManager::delete_topic(const std::string& topic) {
    if (!admin_) return false;
    
    // Delete topic asynchronously
    RdKafka::ErrorCode err = admin_->delete_topic(topic);
    
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to delete topic '" << topic << "': " << RdKafka::err2str(err) << std::endl;
        return false;
    }
    
    // In a full implementation, we would wait for the deletion to complete
    return true;
}

std::vector<std::string> KafkaTopicManager::list_topics(int timeout_ms) {
    if (!admin_) return {};
    
    // List topics with metadata
    // timeout_ms is ignored in this simple implementation
    // In a full implementation, we would use admin_->list_topics() with timeout
    
    // For now, return empty vector (would need to query admin)
    // Note: The Admin object's list_topics returns a future
    // We'll return an empty vector for now as a placeholder
    return {};
}

std::map<std::string, std::string> KafkaTopicManager::describe_topic(const std::string& topic) {
    if (!admin_) return {};
    
    // In a full implementation, we would query topic metadata
    // For now return empty map
    return {};
}

bool KafkaTopicManager::is_initialized() const {
    return admin_ != nullptr;
}
