#include "kafka_consumer.h"
#include <rdkafkacpp.h>
#include <iostream>
#include <chrono>
#include <thread>

KafkaConsumer::KafkaConsumer(const std::string& brokers, const std::string& group_id)
    : brokers_(brokers), group_id_(group_id) {
    // Create configuration object
    std::string errstr;
    
    // Create consumer configuration
    RdKafka::Conf* consumer_conf = RdKafka::Conf::create(RdKafka::Conf::CONF_CONSUMER);
    if (!consumer_conf) {
        std::cerr << "Failed to create Kafka consumer configuration" << std::endl;
        return;
    }
    
    // Set bootstrap brokers
    if (consumer_conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }
    
    // Set group id
    if (consumer_conf->set("group.id", group_id_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set group.id: " << errstr << std::endl;
        return;
    }
    
    // Set auto offset reset
    if (consumer_conf->set("auto.offset.reset", "earliest", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set auto.offset.reset: " << errstr << std::endl;
        return;
    }
    
    // Create the consumer
    consumer_.reset(RdKafka::KafkaConsumer::create(consumer_conf, errstr));
    if (!consumer_) {
        std::cerr << "Failed to create Kafka consumer: " << errstr << std::endl;
        return;
    }
    
    // Delete the configuration object (taken ownership by consumer)
    delete consumer_conf;
    
    // Set rebalance callback
    consumer_->assign_callback(*this, rebalance_cb);
}

KafkaConsumer::~KafkaConsumer() {
    if (consumer_) {
        consumer_->close();
    }
}

bool KafkaConsumer::subscribe(const std::vector<std::string>& topics) {
    if (!consumer_) return false;
    
    // Create topic partition list
    std::vector<RdKafka::TopicPartition*> partitions;
    
    for (const auto& topic : topics) {
        RdKafka::TopicPartition* partition = RdKafka::TopicPartition::create(topic, RdKafka::PARTITION_UA, RdKafka::OFFSET_BEGINNING);
        if (!partition) {
            std::cerr << "Failed to create TopicPartition for: " << topic << std::endl;
            continue;
        }
        partitions.push_back(partition);
    }
    
    // Subscribe
    RdKafka::ErrorCode err = consumer_->assign(partitions);
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to assign partitions: " << RdKafka::err2str(err) << std::endl;
        // Clean up partitions
        for (auto* p : partitions) {
            delete p;
        }
        return false;
    }
    
    // Store the partitions for later cleanup
    // (In a full implementation, we'd keep track of them)
    
    return true;
}

std::string KafkaConsumer::consume(int timeout_ms) {
    if (!consumer_) return "";
    
    // Poll for messages with timeout
    int64_t start_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    while (true) {
        // Poll with timeout
        int64_t elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() - start_time;
        
        if (elapsed >= timeout_ms) {
            return "";  // Timeout reached
        }
        
        RdKafka::Message* msg = consumer_->poll(timeout_ms);
        if (!msg) continue;
        
        if (msg->err()) {
            // Error or eof
            if (msg->err() == RdKafka::ERR__PARTITION_EOF) {
                // End of partition - continue polling
                delete msg;
                continue;
            } else {
                std::cerr << "Consumer error: " << msg->errstr() << std::endl;
                delete msg;
                return "";
            }
        }
        
        // Successful message
        std::string value(msg->payload(), msg->len());
        delete msg;
        return value;
    }
}

bool KafkaConsumer::commit() {
    if (!consumer_) return false;
    
    RdKafka::ErrorCode err = consumer_->commit();
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to commit offsets: " << RdKafka::err2str(err) << std::endl;
        return false;
    }
    return true;
}

void KafkaConsumer::unsubscribe() {
    if (consumer_) {
        consumer_->unassign();
    }
}

bool KafkaConsumer::is_connected() const {
    return consumer_ != nullptr;
}

// Rebalance callback
void KafkaConsumer::rebalance_cb(RdKafka::KafkaConsumer* consumer,
                                  std::vector<RdKafka::TopicPartition*>& partitions,
                                  void* opaque) {
    // Handle rebalance - in a full implementation,
    // we would re-subscribe to the assigned partitions
    std::cerr << "Rebalance event: " << partitions.size() << " partitions assigned" << std::endl;
}
