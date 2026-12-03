#include <gtest/gtest.h>
#include "log_analyzer/ingestor.h"
#include "log_analyzer/parser/format.h"

#include <fstream>
#include <string>
#include <filesystem>

using namespace log_analyzer;

// --- Test helpers ---

static std::string CreateTempFile(const std::string& content, const std::string& suffix = ".log") {
    // Use a fixed temp directory approach
    std::string filepath = "/tmp/log_analyzer_test_" + suffix;
    std::ofstream ofs(filepath);
    ofs << content;
    ofs.close();
    return filepath;
}

static void RemoveTempFile(const std::string& filepath) {
    std::remove(filepath.c_str());
}

// --- Ingestor Test Fixture ---

class IngestorTest : public ::testing::Test {
protected:
    Ingestor ingestor;
};

// --- IngestFile Tests ---

TEST_F(IngestorTest, IngestFileEmpty) {
    std::string emptyFile = CreateTempFile("");
    Ingestor::Result result = ingestor.ingestFile(emptyFile);
    RemoveTempFile(emptyFile);
    EXPECT_EQ(result.success, true);
    EXPECT_EQ(result.entries_loaded, 0);
    EXPECT_EQ(result.errors, 0);
}

TEST_F(IngestorTest, IngestFileNonExistent) {
    Ingestor::Result result = ingestor.ingestFile("/nonexistent/path/log.txt");
    EXPECT_EQ(result.success, false);
    EXPECT_EQ(result.errors, 1);
    EXPECT_EQ(result.entries_loaded, 0);
}

TEST_F(IngestorTest, IngestFileWithValidLines) {
    std::string testFile = CreateTempFile(
        "Jan 15 10:30:45 host app.cpp INFO User logged in\n"
        "Jan 15 10:31:02 host app.cpp WARN Low disk space\n"
        "Feb 20 14:15:30 host app.cpp ERROR Database connection failed\n"
    );
    Ingestor::Result result = ingestor.ingestFile(testFile);
    RemoveTempFile(testFile);
    EXPECT_EQ(result.success, true);
    EXPECT_EQ(result.entries_loaded, 3);
    EXPECT_EQ(result.errors, 0);
}

TEST_F(IngestorTest, IngestFileWithMalformedLines) {
    std::string testFile = CreateTempFile(
        "Jan 15 10:30:45 host app.cpp INFO User logged in\n"
        "This is a malformed line\n"
        "Feb 20 14:15:30 host app.cpp ERROR Database connection failed\n"
    );
    Ingestor::Result result = ingestor.ingestFile(testFile);
    RemoveTempFile(testFile);
    EXPECT_EQ(result.success, true);
    EXPECT_EQ(result.entries_loaded, 2);  // Only 2 valid lines
    EXPECT_EQ(result.errors, 1);  // 1 malformed line
}

TEST_F(IngestorTest, IngestFileWithMixedFormats) {
    std::string testFile = CreateTempFile(
        "Jan 15 10:30:45 host app.cpp INFO User logged in\n"
        "{\"level\":\"ERROR\",\"message\":\"Database connection failed\"}\n"
        "192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234\n"
        "This is a plain message\n"
    );
    Ingestor::Result result = ingestor.ingestFile(testFile);
    RemoveTempFile(testFile);
    EXPECT_EQ(result.success, true);
    EXPECT_EQ(result.entries_loaded, 4);  // All 4 lines are valid
    EXPECT_EQ(result.errors, 0);
}

TEST_F(IngestorTest, IngestFileWithEmptyLines) {
    std::string testFile = CreateTempFile(
        "Jan 15 10:30:45 host app.cpp INFO User logged in\n"
        "\n"
        "Jan 15 10:31:02 host app.cpp WARN Low disk space\n"
        "\n"
        "\n"
        "Feb 20 14:15:30 host app.cpp ERROR Database connection failed\n"
    );
    Ingestor::Result result = ingestor.ingestFile(testFile);
    RemoveTempFile(testFile);
    EXPECT_EQ(result.success, true);
    EXPECT_EQ(result.entries_loaded, 3);  // Empty lines skipped
    EXPECT_EQ(result.errors, 0);
}

// --- tryParseLine Tests ---

TEST_F(IngestorTest, TryParseLineSyslog) {
    std::optional<LogEntry> entry = ingestor.tryParseLine(
        "Jan 15 10:30:45 host app.cpp INFO User logged in"
    );
    EXPECT_TRUE(entry.has_value());
    EXPECT_EQ(entry->GetLogLevel(), LogLevel::INFO);
    EXPECT_EQ(entry->GetMessage(), "User logged in");
}

TEST_F(IngestorTest, TryParseLineUnknownFormat) {
    std::optional<LogEntry> entry = ingestor.tryParseLine(
        "This is completely random text that doesn't match any format"
    );
    EXPECT_FALSE(entry.has_value());
}

TEST_F(IngestorTest, TryParseLineEmptyLine) {
    std::optional<LogEntry> entry = ingestor.tryParseLine("");
    EXPECT_FALSE(entry.has_value());
}

TEST_F(IngestorTest, TryParseLineOnlyWhitespace) {
    std::optional<LogEntry> entry = ingestor.tryParseLine("   \t  ");
    EXPECT_FALSE(entry.has_value());
}

TEST_F(IngestorTest, TryParseLineWithUnknownLevel) {
    std::optional<LogEntry> entry = ingestor.tryParseLine(
        "Jan 15 10:30:45 host app.cpp OBSOLETE Some message"
    );
    // OBSOLETE is not a recognized level, but the line should still parse
    // with UNKNOWN level
    EXPECT_TRUE(entry.has_value());
    EXPECT_EQ(entry->GetRawLogLevel(), "OBSOLETE");
}

// --- normalizeLogEntry Tests ---

TEST_F(IngestorTest, NormalizeLogEntryValid) {
    LogEntry entry = ingestor.normalizeLogEntry(
        LogFormat::SYSLOG,
        "INFO",
        "app.cpp",
        "auth-service",
        "host1",
        1700000000000000000ULL,
        "User logged in"
    );
    EXPECT_TRUE(entry.IsValid());
    EXPECT_EQ(entry.GetLogLevel(), LogLevel::INFO);
    EXPECT_EQ(entry.GetMessage(), "User logged in");
    EXPECT_EQ(entry.GetSourceFile(), "app.cpp");
    EXPECT_EQ(entry.GetServiceName(), "auth-service");
    EXPECT_EQ(entry.GetHostname(), "host1");
    EXPECT_EQ(entry.GetRawLogLevel(), "INFO");
}

TEST_F(IngestorTest, NormalizeLogEntryUnknownLevel) {
    LogEntry entry = ingestor.normalizeLogEntry(
        LogFormat::SYSLOG,
        "UNKNOWN",
        "security.cpp",
        "audit-service",
        "host2",
        2000000000000000000ULL,
        "Access denied"
    );
    EXPECT_EQ(entry.GetLogLevel(), LogLevel::UNKNOWN);
    EXPECT_EQ(entry.GetRawLogLevel(), "UNKNOWN");
    EXPECT_FALSE(log_analyzer::IsKnownLogLevel(entry.GetLogLevel()));
}

TEST_F(IngestorTest, NormalizeLogEntryEmptyMessage) {
    LogEntry entry = ingestor.normalizeLogEntry(
        LogFormat::PLAIN,
        "INFO",
        "app.cpp",
        "service",
        "host",
        1000000000000000000ULL,
        ""
    );
    EXPECT_EQ(entry.GetMessage(), "");
    EXPECT_FALSE(entry.IsValid());
}

TEST_F(IngestorTest, NormalizeLogEntryVeryLongMessage) {
    std::string longMsg(1000, 'x');
    LogEntry entry = ingestor.normalizeLogEntry(
        LogFormat::PLAIN,
        "INFO",
        "app.cpp",
        "service",
        "host",
        1000000000000000000ULL,
        longMsg
    );
    EXPECT_EQ(entry.GetMessage().size(), 1000);
}

// --- extractFields tests (via parser) ---

TEST_F(IngestorTest, ExtractFieldsSyslog) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "Jan 15 10:30:45 host app.cpp INFO User logged in",
        LogFormat::SYSLOG,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message
    );
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "INFO");
    EXPECT_EQ(sourceFile, "app.cpp");
    EXPECT_EQ(hostname, "host");
    EXPECT_EQ(message, "User logged in");
}

TEST_F(IngestorTest, ExtractFieldsJson) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "{\"level\":\"ERROR\",\"message\":\"Database connection failed\"}",
        LogFormat::JSON,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message
    );
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "ERROR");
    EXPECT_EQ(message, "Database connection failed");
}

TEST_F(IngestorTest, ExtractFieldsNginx) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234",
        LogFormat::NGINX,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message
    );
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "INFO");
    EXPECT_EQ(message, "GET /api/users returned 200");
}

TEST_F(IngestorTest, ExtractFieldsPlain) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "ERROR: Database connection failed",
        LogFormat::PLAIN,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message
    );
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(rawLevel, "ERROR");
    EXPECT_EQ(message, "Database connection failed");
}

TEST_F(IngestorTest, ExtractFieldsPlainNoColon) {
    std::string rawLevel, sourceFile, serviceName, hostname, message;
    uint64_t timestampNs = 0;
    
    bool success = extractFields(
        "Just a plain message without level",
        LogFormat::PLAIN,
        sourceFile, serviceName, hostname,
        rawLevel, timestampNs, message
    );
    
    EXPECT_EQ(success, true);
    EXPECT_EQ(message, "Just a plain message without level");
    EXPECT_EQ(rawLevel, "");
}

// --- detectFormat tests ---

TEST_F(IngestorTest, DetectFormatJson) {
    EXPECT_EQ(detectFormat("{\"level\":\"INFO\",\"message\":\"test\"}"), LogFormat::JSON);
    EXPECT_EQ(detectFormat("{ \"level\": \"INFO\", \"message\": \"test\" }"), LogFormat::JSON);
}

TEST_F(IngestorTest, DetectFormatSyslog) {
    EXPECT_EQ(detectFormat("Jan 15 10:30:45 host app.cpp INFO User logged in"), LogFormat::SYSLOG);
    EXPECT_EQ(detectFormat("Feb 20 14:15:30 host app.cpp ERROR Database connection failed"), LogFormat::SYSLOG);
}

TEST_F(IngestorTest, DetectFormatNginx) {
    EXPECT_EQ(detectFormat("192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234"), LogFormat::NGINX);
    EXPECT_EQ(detectFormat("10.0.0.1 - - [01/Feb/2024:08:00:00 +0000] \"GET /status HTTP/1.1\" 200 512"), LogFormat::NGINX);
}

TEST_F(IngestorTest, DetectFormatApache) {
    EXPECT_EQ(detectFormat("192.168.1.1 - - [15/Jan/2024:10:30:45 +0000] \"GET /api/users HTTP/1.1\" 200 1234 \"Mozilla/5.0\""), LogFormat::APACHE);
}

TEST_F(IngestorTest, DetectFormatPlain) {
    EXPECT_EQ(detectFormat("This is a plain log line"), LogFormat::PLAIN);
    EXPECT_EQ(detectFormat(""), LogFormat::PLAIN);
    EXPECT_EQ(detectFormat("   "), LogFormat::PLAIN);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
