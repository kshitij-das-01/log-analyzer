#include <gtest/gtest.h>
#include "log_analyzer/parser/format.h"

using namespace log_analyzer;

// --- Test Format Detection ---

TEST(ParserTest, DetectFormatJson) {
    EXPECT_EQ(detectFormat("{ \"level\": \"INFO\", \"message\": \"test\" }"), LogFormat::JSON);
    EXPECT_EQ(detectFormat("{\"level\":\"INFO\",\"message\":\"test\"}"), LogFormat::JSON);
}

TEST(ParserTest, DetectFormatSyslog) {
    EXPECT_EQ(detectFormat("Jan 15 10:30:45 host app.cpp INFO User logged in"), LogFormat::SYSLOG);
    EXPECT_EQ(detectFormat("Feb 20 14:15:30 host app.cpp ERROR Database connection failed"), LogFormat::SYSLOG);
}

TEST(ParserTest, DetectFormatNginx) {
    EXPECT_EQ(detectFormat("192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234"), LogFormat::NGINX);
    EXPECT_EQ(detectFormat("10.0.0.1 - - [01/Feb/2024:08:00:00 +0000] \"GET /status HTTP/1.1\" 200 512"), LogFormat::NGINX);
}

TEST(ParserTest, DetectFormatApache) {
    EXPECT_EQ(detectFormat("192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234 \"Mozilla/5.0\""), LogFormat::APACHE);
}

TEST(ParserTest, DetectFormatPlain) {
    EXPECT_EQ(detectFormat("This is a plain log line"), LogFormat::PLAIN);
    EXPECT_EQ(detectFormat(""), LogFormat::PLAIN);
    EXPECT_EQ(detectFormat("   "), LogFormat::PLAIN);
}

TEST(ParserTest, DetectFormatUnknown) {
    EXPECT_EQ(detectFormat("random text without pattern"), LogFormat::PLAIN);
}

// --- Test Field Extraction ---

TEST(ParserTest, ExtractFieldsSyslog) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "Jan 15 10:30:45 host app.cpp INFO User logged in",
        LogFormat::SYSLOG,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    EXPECT_GT(timestampNs, 0ULL);  // Timestamp should be parsed from syslog line
    EXPECT_EQ(rawLevel, "INFO");
    EXPECT_EQ(sourceFile, "app.cpp");
    EXPECT_EQ(hostname, "host");
    EXPECT_EQ(message, "User logged in");
}

TEST(ParserTest, ExtractFieldsSyslogTimestampParsed) {
    // Verify that syslog timestamps are actually parsed to epoch nanoseconds
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "Jan 15 10:30:45 host app.cpp INFO User logged in",
        LogFormat::SYSLOG,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    // Jan 15 2026 10:30:45 UTC = ~1768463445 seconds from epoch
    // In nanoseconds: ~1768463445000000000
    EXPECT_GT(timestampNs, 1700000000000000000ULL);  // After year 2023
    EXPECT_LT(timestampNs, 1800000000000000000ULL);  // Before year 2027
}

TEST(ParserTest, ExtractFieldsJson) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "{\"level\":\"ERROR\",\"message\":\"Database connection failed\"}",
        LogFormat::JSON,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "ERROR");
    EXPECT_EQ(message, "Database connection failed");
}

TEST(ParserTest, ExtractFieldsNginx) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234",
        LogFormat::NGINX,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "INFO");
    EXPECT_EQ(message, "GET /api/users returned 200");
}

TEST(ParserTest, ExtractFieldsPlain) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "ERROR: Database connection failed",
        LogFormat::PLAIN,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "ERROR");
    EXPECT_EQ(message, "Database connection failed");
}

TEST(ParserTest, ExtractFieldsPlainNoColon) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "Just a plain message without level",
        LogFormat::PLAIN,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message);
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(message, "Just a plain message without level");
    EXPECT_EQ(rawLevel, "");
}

// --- Test NormalizeLogEntry ---

TEST(ParserTest, NormalizeLogEntry) {
    LogEntry entry = normalizeLogEntry(
        "app.cpp",
        "auth-service",
        "host1",
        1700000000000000000ULL,
        "INFO",
        "User logged in"
    );
    
    EXPECT_EQ(entry.GetTimestampNs(), 1700000000000000000ULL);
    EXPECT_EQ(entry.GetLogLevel(), LogLevel::INFO);
    EXPECT_EQ(entry.GetSourceFile(), "app.cpp");
    EXPECT_EQ(entry.GetServiceName(), "auth-service");
    EXPECT_EQ(entry.GetHostname(), "host1");
    EXPECT_EQ(entry.GetMessage(), "User logged in");
    EXPECT_EQ(entry.GetRawLogLevel(), "INFO");
    EXPECT_TRUE(entry.IsValid());
}

TEST(ParserTest, NormalizeLogEntryUnknownLevel) {
    LogEntry entry = normalizeLogEntry(
        "security.cpp",
        "audit-service",
        "host2",
        2000000000000000000ULL,
        "UNKNOWN",
        "Access denied");
    
    EXPECT_EQ(entry.GetLogLevel(), LogLevel::UNKNOWN);
    EXPECT_EQ(entry.GetRawLogLevel(), "UNKNOWN");
    EXPECT_FALSE(log_analyzer::IsKnownLogLevel(entry.GetLogLevel()));
}

TEST(ParserTest, NormalizeLogEntryEdgeCases) {
    // Empty message
    LogEntry entry1 = normalizeLogEntry(
        "app.cpp",
        "service",
        "host",
        1000000000000000000ULL,
        "INFO",
        "");
    
    EXPECT_EQ(entry1.GetMessage(), "");
    EXPECT_FALSE(entry1.IsValid());
    
    // Very long message
    std::string longMsg(1000, 'x');
    LogEntry entry2 = normalizeLogEntry(
        "app.cpp",
        "service",
        "host",
        1000000000000000000ULL,
        "INFO",
        longMsg);
    
    EXPECT_EQ(entry2.GetMessage().size(), 1000);
}

// --- Ingestor Tests ---

// Note: Ingestor tests require the full build, but we test the parsing functions which are the core logic

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
