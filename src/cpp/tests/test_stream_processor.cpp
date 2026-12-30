#include <gtest/gtest.h>
#include "log_analyzer/InMemoryIndex.h"
#include "log_analyzer/LogEntry.h"
#include "log_analyzer/LogLevel.h"
#include "kafka/kafka_consumer.h"
#include "stream_processor/stream_processor.h"

using namespace log_analyzer;

// Mock KafkaConsumer that returns predefined messages
class MockKafkaConsumer : public KafkaConsumer {
public:
    explicit MockKafkaConsumer() : KafkaConsumer("", "test-group") {}
    
    void set_messages(std::vector<std::string> messages) {
        messages_ = std::move(messages);
        index_ = 0;
    }
    
    std::string consume(int timeout_ms) override {
        (void)timeout_ms;
        if (index_ < messages_.size()) {
            return messages_[index_++];
        }
        return "";
    }
    
    bool subscribe(const std::vector<std::string>& topics) override { return true; }
    bool commit() override { return true; }
    void unsubscribe() override {}
    bool is_connected() const override { return true; }

private:
    std::vector<std::string> messages_;
    size_t index_ = 0;
};

TEST(StreamProcessorTest, ProcessJsonMessage) {
    InMemoryIndex index;
    MockKafkaConsumer consumer;
    consumer.set_messages({
        R"({"timestamp":"1700000000000000000","log_level":"INFO","source_file":"app.cpp","service_name":"auth","hostname":"host1","message":"User logged in","raw_log_level":"INFO"})",
        R"({"timestamp":"1700000001000000000","log_level":"ERROR","source_file":"db.cpp","service_name":"auth","hostname":"host1","message":"Connection failed","raw_log_level":"ERROR"})",
    });
    
    StreamProcessor processor(consumer, index);
    
    // Process first message
    std::string msg1 = consumer.consume(1000);
    bool result1 = processor.process_message(msg1);
    EXPECT_TRUE(result1);
    
    // Process second message
    std::string msg2 = consumer.consume(1000);
    bool result2 = processor.process_message(msg2);
    EXPECT_TRUE(result2);
    
    // Verify index has 2 entries
    EXPECT_EQ(index.GetSize(), 2ULL);
    
    // Query all entries
    QueryParams params;
    auto results = index.Query(params);
    ASSERT_EQ(results.size(), 2);
    
    EXPECT_EQ(results[0]->GetSourceFile(), "app.cpp");
    EXPECT_EQ(results[0]->GetMessage(), "User logged in");
    EXPECT_EQ(results[0]->GetLogLevel(), LogLevel::INFO);
    
    EXPECT_EQ(results[1]->GetSourceFile(), "db.cpp");
    EXPECT_EQ(results[1]->GetMessage(), "Connection failed");
    EXPECT_EQ(results[1]->GetLogLevel(), LogLevel::ERROR);
}

TEST(StreamProcessorTest, ProcessInvalidJsonRejected) {
    InMemoryIndex index;
    MockKafkaConsumer consumer;
    
    StreamProcessor processor(consumer, index);
    
    // Empty message
    EXPECT_FALSE(processor.process_message(""));
    
    // Non-JSON message
    EXPECT_FALSE(processor.process_message("not json"));
    
    // Missing required fields
    EXPECT_FALSE(processor.process_message(R"({"log_level":"INFO","message":"test"})"));
    
    // Index should be empty
    EXPECT_EQ(index.GetSize(), 0ULL);
}

TEST(StreamProcessorTest, ProcessMessageWithRawLogLevelFallback) {
    InMemoryIndex index;
    MockKafkaConsumer consumer;
    consumer.set_messages({
        R"({"timestamp":"0","log_level":"WARN","source_file":"net.cpp","service_name":"net","hostname":"host","message":"Timeout","raw_log_level":"WARNING"})",
    });
    
    StreamProcessor processor(consumer, index);
    
    std::string msg = consumer.consume(1000);
    bool result = processor.process_message(msg);
    EXPECT_TRUE(result);
    
    EXPECT_EQ(index.GetSize(), 1ULL);
    
    QueryParams params;
    auto results = index.Query(params);
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0]->GetRawLogLevel(), "WARNING");
}
