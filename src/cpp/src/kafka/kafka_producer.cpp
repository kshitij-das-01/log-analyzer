#include "kafka_producer.h"
#include <rdkafkacpp.h>
#include <rdkafka.h>
#include <iostream>
#include <chrono>
#include <thread>

KafkaProducer::KafkaProducer(const std::string& brokers) : brokers_(brokers) {
    std::string errstr;

    RdKafka::Conf* conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
    if (!conf) {
        std::cerr << "Failed to create Kafka configuration" << std::endl;
        return;
    }

    if (conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }

    producer_.reset(RdKafka::Producer::create(conf, errstr));
    if (!producer_) {
        std::cerr << "Failed to create Kafka producer: " << errstr << std::endl;
        return;
    }

    delete conf;
}

KafkaProducer::~KafkaProducer() {
    if (producer_) {
        producer_->flush(10000);
    }
}

bool KafkaProducer::produce(const std::string& topic, const std::string& key, const std::string& value) {
    if (!producer_) return false;

    RdKafka::ErrorCode err = producer_->produce(
        topic,
        RdKafka::Topic::PARTITION_UA,
        RD_KAFKA_MSG_F_COPY,
        const_cast<std::string*>(&value),
        value.size(),
        key.empty() ? NULL : &key,
        key.empty() ? 0 : key.size(),
        0,  // timestamp
        NULL  // msg_opaque
    );

    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to produce message: " << RdKafka::err2str(err) << std::endl;
        return false;
    }

    producer_->poll(0);
    return true;
}

bool KafkaProducer::flush(int timeout_ms) {
    if (!producer_) return false;
    RdKafka::ErrorCode err = producer_->flush(timeout_ms);
    return err == RdKafka::ERR_NO_ERROR;
}

bool KafkaProducer::is_connected() const {
    return producer_ != nullptr;
}
