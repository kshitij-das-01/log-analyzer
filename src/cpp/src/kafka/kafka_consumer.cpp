#include "kafka_consumer.h"
#include <rdkafkacpp.h>
#include <iostream>
#include <chrono>
#include <thread>

KafkaConsumer::KafkaConsumer(const std::string& brokers, const std::string& group_id)
    : brokers_(brokers), group_id_(group_id) {
    std::string errstr;

    RdKafka::Conf* consumer_conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
    if (!consumer_conf) {
        std::cerr << "Failed to create Kafka consumer configuration" << std::endl;
        return;
    }

    if (consumer_conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }

    if (consumer_conf->set("group.id", group_id_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set group.id: " << errstr << std::endl;
        return;
    }

    if (consumer_conf->set("auto.offset.reset", "earliest", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set auto.offset.reset: " << errstr << std::endl;
        return;
    }

    consumer_.reset(RdKafka::KafkaConsumer::create(consumer_conf, errstr));
    if (!consumer_) {
        std::cerr << "Failed to create Kafka consumer: " << errstr << std::endl;
        return;
    }

    delete consumer_conf;
}

KafkaConsumer::~KafkaConsumer() {
    if (consumer_) {
        consumer_->close();
    }
}

bool KafkaConsumer::subscribe(const std::vector<std::string>& topics) {
    if (!consumer_) return false;

    RdKafka::ErrorCode err = consumer_->subscribe(topics);
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to subscribe: " << RdKafka::err2str(err) << std::endl;
        return false;
    }

    return true;
}

std::string KafkaConsumer::consume(int timeout_ms) {
    if (!consumer_) return "";

    RdKafka::Message* msg = consumer_->consume(timeout_ms);
    if (!msg) return "";

    if (msg->err()) {
        std::cerr << "Consumer error: " << msg->errstr() << std::endl;
        delete msg;
        return "";
    }

    std::string value(static_cast<const char*>(msg->payload()), msg->len());
    delete msg;
    return value;
}

bool KafkaConsumer::commit() {
    if (!consumer_) return false;

    RdKafka::ErrorCode err = consumer_->commitSync();
    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to commit offsets: " << RdKafka::err2str(err) << std::endl;
        return false;
    }
    return true;
}

void KafkaConsumer::unsubscribe() {
    if (consumer_) {
        consumer_->unsubscribe();
    }
}

bool KafkaConsumer::is_connected() const {
    return consumer_ != nullptr;
}
