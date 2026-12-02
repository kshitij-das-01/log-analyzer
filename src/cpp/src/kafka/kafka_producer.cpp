#include "kafka_producer.h"
#include <rdkafkacpp.h>
#include <iostream>
#include <chrono>
#include <thread>

KafkaProducer::KafkaProducer(const std::string& brokers) : brokers_(brokers) {
    // Create configuration object
    std::string errstr;
    
    // Set bootstrap brokers
    std::string conf_str = "bootstrap.servers=" + brokers;
    
    // Create configuration object
    RdKafka::Conf* conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
    if (!conf) {
        std::cerr << "Failed to create Kafka configuration" << std::endl;
        return;
    }
    
    // Set bootstrap servers
    if (conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }
    
    // Set delivery report callback
    if (conf->set("dr.msg_cb", "1", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set dr.msg_cb: " << errstr << std::endl;
        return;
    }
    
    // Create the producer
    producer_.reset(RdKafka::Producer::create(conf, errstr));
    if (!producer_) {
        std::cerr << "Failed to create Kafka producer: " << errstr << std::endl;
        return;
    }
    
    // Delete the configuration object (taken ownership by producer)
    delete conf;
}

KafkaProducer::~KafkaProducer() {
    if (producer_) {
        producer_->flush(10000);
    }
}

bool KafkaProducer::produce(const std::string& topic, const std::string& key, const std::string& value) {
    if (!producer_) return false;
    
    // Create topic object
    RdKafka::Topic* topic_obj = RdKafka::Topic::create(producer_.get(), topic, NULL, NULL);
    if (!topic_obj) {
        std::cerr << "Failed to create Kafka topic object" << std::endl;
        return false;
    }
    
    // Produce message
    RdKafka::ErrorCode err = producer_->produce(
        topic_obj,
        RdKafka::PARTITION_UA,
        RdKafka::MSGFLAGS_NO_SYNC,
        const_cast<std::string*>(&value),
        key.empty() ? NULL : &key
    );
    
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to produce message: " << RdKafka::err2str(err) << std::endl;
        delete topic_obj;
        return false;
    }
    
    // Async produce - need to flush for sync behavior
    producer_->poll(0);
    
    delete topic_obj;
    return true;
}

bool KafkaProducer::flush(int timeout_ms) {
    if (!producer_) return false;
    
    // Wait for all messages to be delivered
    producer_->flush(timeout_ms);
    return true;
}

bool KafkaProducer::is_connected() const {
    return producer_ != nullptr;
}

// Delivery report callback
void KafkaProducer::dr_msg_cb(RdKafka::Message& message, void* opaque) {
    // Called when a message is delivered or fails
    if (message.err()) {
        std::cerr << "Message delivery failed: " << message.errstr() << std::endl;
    } else {
        // std::cerr << "Message delivered (" << message.len() << " bytes) to topic " << message.topic_name() << std::endl;
    }
}
