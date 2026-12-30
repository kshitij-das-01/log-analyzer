#include <log_analyzer/bindings/bindings.h>
#include <log_analyzer/InMemoryIndex.h>
#include <log_analyzer/QueryParams.h>
#include <log_analyzer/LogEntry.h>
#include <log_analyzer/LogLevel.h>
#include <kafka/kafka_producer.h>
#include <kafka/kafka_consumer.h>
#include <kafka/kafka_topic_manager.h>
#include <cctype>
#include <chrono>
#include <ctime>
#include <sstream>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <map>
#include <unordered_map>
#include <vector>
#include <stdexcept>

// Global InMemoryIndex instance
log_analyzer::InMemoryIndex g_index;

// Helper: convert Python dict to C++ QueryParams
py::object dict_to_query_params(py::dict params) {
    log_analyzer::QueryParams qp;

    if (params.contains("start_time_ns")) {
        py::object val = params["start_time_ns"];
        if (!val.is_none())
            qp.start_time_ns = val.cast<uint64_t>();
    }
    if (params.contains("end_time_ns")) {
        py::object val = params["end_time_ns"];
        if (!val.is_none())
            qp.end_time_ns = val.cast<uint64_t>();
    }
    if (params.contains("log_level")) {
        py::object val = params["log_level"];
        if (!val.is_none())
            qp.log_level = static_cast<log_analyzer::LogLevel>(val.cast<int>());
    }
    if (params.contains("service_name")) {
        py::object val = params["service_name"];
        if (!val.is_none())
            qp.service_name = val.cast<std::string>();
    }
    if (params.contains("text_query")) {
        py::object val = params["text_query"];
        if (!val.is_none())
            qp.text_query = val.cast<std::string>();
    }
    if (params.contains("limit")) {
        py::object val = params["limit"];
        if (!val.is_none())
            qp.limit = val.cast<uint64_t>();
    }

    return py::cast(qp);
}

// Helper: safely convert LogEntry to Python dict — copies strings to avoid dangling references
py::dict log_entry_to_dict_safe(const log_analyzer::LogEntry* entry) {
    py::dict result;

    if (entry != nullptr) {
        // Copy strings into Python-owned storage to prevent dangling references
        result["timestamp"] = py::str(entry->ToIso8601());
        result["log_level"] = py::str(entry->ToLogLevelString());
        result["source_file"] = py::str(entry->GetSourceFile());
        result["service_name"] = py::str(entry->GetServiceName());
        result["hostname"] = py::str(entry->GetHostname());
        result["message"] = py::str(entry->GetMessage());
        result["raw_log_level"] = py::str(entry->GetRawLogLevel());
    } else {
        result["timestamp"] = py::str("");
        result["log_level"] = py::str("INFO");
        result["source_file"] = py::str("");
        result["service_name"] = py::str("");
        result["hostname"] = py::str("");
        result["message"] = py::str("");
        result["raw_log_level"] = py::str("");
    }
    return result;
}

// Parse a syslog timestamp ("Mon DD HH:MM:SS") using the current year, in UTC.
// Returns epoch nanoseconds, or 0 if the timestamp cannot be parsed.
uint64_t parse_syslog_timestamp_ns(const std::string& month_str,
                                   const std::string& day_str,
                                   const std::string& time_str) {
    static const std::unordered_map<std::string, int> month_map = {
        {"jan", 1}, {"feb", 2}, {"mar", 3}, {"apr", 4},
        {"may", 5}, {"jun", 6}, {"jul", 7}, {"aug", 8},
        {"sep", 9}, {"oct", 10}, {"nov", 11}, {"dec", 12},
    };

    std::string month_lower;
    for (char c : month_str) {
        month_lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    auto month_it = month_map.find(month_lower);
    if (month_it == month_map.end()) {
        return 0;
    }

    int day = 0, hour = 0, minute = 0, second = 0;
    try {
        day = std::stoi(day_str);
        hour = std::stoi(time_str.substr(0, 2));
        minute = std::stoi(time_str.substr(3, 2));
        second = std::stoi(time_str.substr(6, 2));
    } catch (...) {
        return 0;
    }

    // Syslog carries no year — use the current year.
    const auto now = std::chrono::system_clock::now();
    const std::time_t now_tt = std::chrono::system_clock::to_time_t(now);
    const std::tm* now_tm = std::gmtime(&now_tt);
    const int year = now_tm->tm_year + 1900;

    std::tm tm{};
    tm.tm_year = year - 1900;
    tm.tm_mon = month_it->second - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    tm.tm_isdst = 0;

    const std::time_t epoch = timegm(&tm);
    if (epoch == -1) {
        return 0;
    }
    return static_cast<uint64_t>(epoch) * 1'000'000'000ULL;
}

// Parse one syslog file and insert entries into the global index.
// Returns the number of entries inserted. Unparseable lines are skipped.
int populate_syslog_file(const std::string& path) {
    std::ifstream stream(path);
    if (!stream.is_open()) {
        return 0;
    }

    int count = 0;
    std::string line;
    while (std::getline(stream, line)) {
        // "Mon DD HH:MM:SS host source_file level message"
        std::istringstream iss(line);
        std::string month_str, day_str, time_str, host, source_file, level;
        if (!(iss >> month_str >> day_str >> time_str >> host >> source_file >> level)) {
            continue;
        }
        // Message is the remainder of the line (may contain spaces)
        std::string message;
        std::getline(iss >> std::ws, message);

        uint64_t timestamp_ns = parse_syslog_timestamp_ns(month_str, day_str, time_str);

        // Service = source filename without the .cpp extension
        size_t dot_pos = source_file.find(".cpp");
        std::string service = (dot_pos != std::string::npos)
                                  ? source_file.substr(0, dot_pos)
                                  : source_file;

        log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
            timestamp_ns, level, source_file, service, host, message);
        g_index.Insert(entry);
        count++;
    }
    return count;
}

// Populate InMemoryIndex from syslog-format log files
int populate_from_log_files(const std::string& log_dir) {
    int total_count = 0;
    total_count += populate_syslog_file(log_dir + "/app1.log");
    total_count += populate_syslog_file(log_dir + "/system.log");
    return total_count;
}

// Index size accessor
size_t index_size() {
    return g_index.GetSize();
}

// Helper: convert Python dict to C++ QueryParams (safe version)
log_analyzer::QueryParams dict_to_query_params_safe(py::dict params) {
    log_analyzer::QueryParams qp;

    if (params.contains("start_time_ns")) {
        py::object val = params["start_time_ns"];
        if (!val.is_none())
            qp.start_time_ns = val.cast<uint64_t>();
    }
    if (params.contains("end_time_ns")) {
        py::object val = params["end_time_ns"];
        if (!val.is_none())
            qp.end_time_ns = val.cast<uint64_t>();
    }
    if (params.contains("log_level")) {
        py::object val = params["log_level"];
        if (!val.is_none())
            qp.log_level = static_cast<log_analyzer::LogLevel>(val.cast<int>());
    }
    if (params.contains("service_name")) {
        py::object val = params["service_name"];
        if (!val.is_none())
            qp.service_name = val.cast<std::string>();
    }
    if (params.contains("text_query")) {
        py::object val = params["text_query"];
        if (!val.is_none())
            qp.text_query = val.cast<std::string>();
    }
    if (params.contains("limit")) {
        py::object val = params["limit"];
        if (!val.is_none())
            qp.limit = val.cast<uint64_t>();
    }

    return qp;
}

// Exception-safe query with GIL management
py::dict query_with_gil_management(py::dict params) {
    // The GIL is assumed to be held by the caller (Python),
    // but we ensure proper exception safety

    log_analyzer::QueryParams qp = dict_to_query_params_safe(params);

    // Query returns const LogEntry*
    std::vector<const log_analyzer::LogEntry*> entries = g_index.Query(qp);

    std::vector<py::dict> results;
    results.reserve(entries.size());

    for (auto* entry : entries) {
        results.push_back(log_entry_to_dict_safe(entry));
    }

    // Convert vector<py::dict> to py::list for the return
    py::list result_list;
    for (const auto& dict : results) {
        result_list.append(dict);
    }

    // Return as dict with 'results' key
    py::dict result;
    result["results"] = result_list;
    return result;
}

// Exception-safe wrapper for index_size
py::dict index_size_safe() {
    try {
        size_t size = index_size();
        py::dict result;
        result["size"] = size;
        return result;
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Error getting index size");
        throw py::error_already_set();
    }
}

namespace {

// True if s is non-empty and consists entirely of decimal digits.
bool is_all_digits(std::string_view s) {
    if (s.empty()) {
        return false;
    }
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

// Parse a numeric epoch-nanoseconds string; returns 0 on failure.
uint64_t parse_epoch_ns(std::string_view ts) {
    if (!is_all_digits(ts)) {
        return 0;
    }
    try {
        return std::stoull(std::string(ts));
    } catch (...) {
        return 0;
    }
}

// Parse the fractional-second digits after '.' into nanoseconds.
uint64_t parse_fractional_ns(const std::string& ts) {
    const auto dot_pos = ts.find('.');
    if (dot_pos == std::string::npos) {
        return 0;
    }
    std::string frac;
    for (size_t i = dot_pos + 1; i < ts.size() &&
         std::isdigit(static_cast<unsigned char>(ts[i])); ++i) {
        frac.push_back(ts[i]);
    }
    if (frac.empty()) {
        return 0;
    }
    frac.resize(9, '0');
    return std::stoull(frac);
}

// Parse an ISO 8601 timestamp ("YYYY-MM-DDTHH:MM:SS[.fff]Z") to epoch ns.
uint64_t parse_iso8601_ns(const std::string& ts) {
    std::tm tm{};
    if (strptime(ts.c_str(), "%Y-%m-%dT%H:%M:%S", &tm) == nullptr) {
        return 0;
    }
    const time_t epoch = timegm(&tm);
    if (epoch == -1) {
        return 0;
    }
    return static_cast<uint64_t>(epoch) * 1'000'000'000ULL + parse_fractional_ns(ts);
}

}  // namespace

// Parse a timestamp string (numeric epoch-ns or ISO 8601) to nanoseconds.
// Returns 0 when the string is empty or cannot be parsed.
uint64_t parse_timestamp_to_ns(const std::string& ts) {
    const uint64_t numeric = parse_epoch_ns(ts);
    if (numeric != 0) {
        return numeric;
    }
    return parse_iso8601_ns(ts);
}

// Exception-safe wrapper for reload_index
py::dict reload_index_safe(const py::list& entries_list) {
    try {
        // Convert Python list of dicts to vector<LogEntry>
        std::vector<log_analyzer::LogEntry> entries;
        entries.reserve(entries_list.size());

        for (auto item : entries_list) {
            py::dict entry_dict = item.cast<py::dict>();

            // Extract fields from the dict
            std::string timestamp_str = entry_dict.contains("timestamp") ? entry_dict["timestamp"].cast<std::string>() : "";
            std::string log_level_str = entry_dict.contains("log_level") ? entry_dict["log_level"].cast<std::string>() : "INFO";
            std::string source_file = entry_dict.contains("source_file") ? entry_dict["source_file"].cast<std::string>() : "";
            std::string service_name = entry_dict.contains("service_name") ? entry_dict["service_name"].cast<std::string>() : "";
            std::string hostname = entry_dict.contains("hostname") ? entry_dict["hostname"].cast<std::string>() : "";
            std::string message = entry_dict.contains("message") ? entry_dict["message"].cast<std::string>() : "";

            // Parse timestamp (numeric epoch-ns or ISO 8601)
            uint64_t timestamp_ns = parse_timestamp_to_ns(timestamp_str);

            // Use provided service_name; fall back to source_file without extension
            std::string svc = service_name;
            if (svc.empty()) {
                size_t dot_pos = source_file.find_last_of(".");
                svc = (dot_pos != std::string::npos) ? source_file.substr(0, dot_pos) : source_file;
            }

            // Create LogEntry — CreateFromRaw parses the log level internally
            log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
                timestamp_ns,
                log_level_str,
                source_file,
                svc,
                hostname,
                message
            );
            entries.push_back(entry);
        }

        // Reload the index
        g_index.ReloadIndex(entries);

        py::dict result;
        result["status"] = "ok";
        result["entries_loaded"] = entries.size();
        return result;
    } catch (const std::exception& e) {
        PyErr_SetString(PyExc_RuntimeError, e.what());
        throw py::error_already_set();
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Unknown error in reload_index");
        throw py::error_already_set();
    }
}

// Exception-safe wrapper for populate_from_log_files
int populate_from_log_files_safe(const std::string& log_dir) {
    try {
        return populate_from_log_files(log_dir);
    } catch (const std::exception& e) {
        PyErr_SetString(PyExc_RuntimeError, e.what());
        throw py::error_already_set();
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Unknown error in populate_from_log_files");
        throw py::error_already_set();
    }
}

// pybind11 module definition
namespace py = pybind11;

PYBIND11_MODULE(log_analyzer_bindings, m) {
    // query_index wrapped with exception safety and safe dict conversion
    m.def("query_index", [](py::dict params) -> py::dict {
        return query_with_gil_management(params);
    }, "Query the InMemoryIndex with Python dict params",
         py::arg("params"));

    // index_size: Get current InMemoryIndex size — safe version
    m.def("index_size", &index_size_safe, "Get current InMemoryIndex size");

    // populate_from_log_files: Parse syslog files and insert into InMemoryIndex
    m.def("populate_from_log_files", [](const std::string& log_dir) -> int {
        return populate_from_log_files_safe(log_dir);
    }, "Parse syslog files and insert into InMemoryIndex",
         py::arg("log_dir"));

    // reload_index: Reload InMemoryIndex from a list of entry dicts
    m.def("reload_index", [](py::list entries_list) -> py::dict {
        return reload_index_safe(entries_list);
    }, "Reload InMemoryIndex from a list of entry dictionaries",
         py::arg("entries_list"));

    // Kafka Pybind11 Bindings
    py::class_<KafkaProducer>(m, "KafkaProducer")
        .def(py::init<const std::string&>())
        .def("produce", &KafkaProducer::produce)
        .def("flush", &KafkaProducer::flush)
        .def("is_connected", &KafkaProducer::is_connected);

    py::class_<KafkaConsumer>(m, "KafkaConsumer")
        .def(py::init<const std::string&, const std::string&>())
        .def("subscribe", &KafkaConsumer::subscribe)
        .def("consume", &KafkaConsumer::consume)
        .def("commit", &KafkaConsumer::commit);

    py::class_<KafkaTopicManager>(m, "KafkaTopicManager")
        .def(py::init<const std::string&>())
        .def("create_topic", &KafkaTopicManager::create_topic)
        .def("list_topics", &KafkaTopicManager::list_topics)
        .def("delete_topic", &KafkaTopicManager::delete_topic);

    m.attr("KAFKA_AVAILABLE") = py::bool_(true);
}
