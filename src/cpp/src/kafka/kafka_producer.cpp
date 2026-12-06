#include "kafka_producer.h"
#include <rdkafkacpp.h>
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

    // --- Core producer configuration ---
    if (conf->set("bootstrap.servers", brokers_, errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set bootstrap.servers: " << errstr << std::endl;
        return;
    }

    // --- Reliability configuration (Phase 2) ---
    // acks=all: Wait for all replicas to acknowledge the message before considering it delivered
    if (conf->set("acks", "all", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set acks: " << errstr << std::endl;
        return;
    }

    // enable.idempotence=true: Enable idempotent producer; prevents duplicate messages on retry
    if (conf->set("enable.idempotence", "true", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set enable.idempotence: " << errstr << std::endl;
        return;
    }

    // retry.backoff.ms: Base for exponential backoff between retries (ms)
    if (conf->set("retry.backoff.ms", "200", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set retry.backoff.ms: " << errstr << std::endl;
        return;
    }

    // max.in.flight.requests.per.connection: Limit to 5 for at-least-once semantics
    // (default is 5; keeping explicit for clarity)
    if (conf->set("max.in.flight.requests.per.connection", "5", errstr) != RdKafka::Conf::CONF_OK) {
        std::cerr << "Failed to set max.in.flight.requests.per.connection: " << errstr << std::endl;
        return;
    }

    // --- Producer creation ---
    producer_.reset(RdKafka::Producer::create(conf, errstr));
    if (!producer_) {
        std::cerr << "Failed to create Kafka producer: " << errstr << std::endl;
        return;
    }

    // Poll thread for delivery reports (required by librdkafka)
    producer_->poll(0);

    delete conf;
}

KafkaProducer::~KafkaProducer() {
    if (producer_) {
        producer_->flush(5000);  // Wait up to 5s for pending messages to be delivered
    }
}

bool KafkaProducer::produce(const std::string& topic,
                            const char* key,
                            size_t key_len,
                            const char* value,
                            size_t val_len) {
    std::string errstr;

    // Create topic object if not already created
    RdKafka::Topic* topic_obj = RdKafka::Topic::create(producer_.get(),
                                                        topic,
                                                        RdKafka::Topic::PARTITION_UA,
                                                        errstr);
    if (!topic_obj) {
        std::cerr << "Failed to create Kafka topic object: " << errstr << std::endl;
        return false;
    }

    // Produce the message
    RdKafka::ErrorCode err = producer_->produce(
        topic_obj,
        RdKafka::Topic::PARTITION_UA,  // let rdkafka select partition (we provide key)
        RdKafka::MSGFLAGS_NONE,
        const_cast<void*>(reinterpret_cast<const void*>(value)),  // message value
        val_len,
        const_cast<void*>(reinterpret_cast<const void*>(key)),  // key
        key_len,
        0,  // opaque
        &KafkaProducer::dr_msg_cb,  // delivery report callback
        this);

    if (err != RdKafka::ERR_NO_ERROR) {
        std::cerr << "Failed to produce message to Kafka topic " << topic
                  << ": " << RdKafka::err2str(err) << std::endl;
        delete topic_obj;
        return false;
    }

    // Poll for delivery reports (non-blocking)
    producer_->poll(0);

    delete topic_obj;
    return true;
}

void KafkaProducer::dr_msg_cb(RdKafka::Message& message, void* opaque) {
    // Delivery report callback — log errors, track statistics
    KafkaProducer* self = static_cast<KafkaProducer*>(opaque);
    if (message.err()) {
        std::cerr << "[kafka] Message delivery failed: " << message.errstr()
                  << " for topic " << message.topic_name() << std::endl;
    } else {
        // Optional: log successful delivery
        // std::cerr << "[kafka] Message delivered to topic " << message.topic_name()
        //           << " partition " << message.partition() << " offset " << message.offset() << std::endl;
    }
}

bool KafkaProducer::is_connected() const {
    return producer_ != nullptr && producer_->out_len() > 0;
}

bool KafkaProducer::flush(int timeout_ms) {
    if (producer_) {
        return producer_->flush(timeout_ms) == RdKafka::ERR_NO_ERROR;
    }
    return false;
}
