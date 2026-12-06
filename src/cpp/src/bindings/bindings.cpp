#include <log_analyzer/bindings/bindings.h>
#include <log_analyzer/InMemoryIndex.h>
#include <log_analyzer/QueryParams.h>
#include <log_analyzer/LogEntry.h>
#include <log_analyzer/LogLevel.h>
#include <kafka/kafka_producer.h>
#include <kafka/kafka_consumer.h>
#include <kafka/kafka_topic_manager.h>
#include <sstream>
#include <fstream>
#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <stdexcept>

namespace {

// Global InMemoryIndex instance
log_analyzer::InMemoryIndex g_index;

// Helper: convert Python dict to C++ QueryParams
log_analyzer::QueryParams dict_to_query_params(py::dict params) {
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

// Query the InMemoryIndex using pybind11
std::vector<py::dict> query_index_safe(py::dict params) {
    log_analyzer::QueryParams qp = dict_to_query_params(params);

    // Query returns const LogEntry*
    std::vector<const log_analyzer::LogEntry*> entries = g_index.Query(qp);

    std::vector<py::dict> results;
    results.reserve(entries.size());

    for (auto* entry : entries) {
        // Safe copy — each dict owns its own string data
        results.push_back(log_entry_to_dict_safe(entry));
    }

    return results;
}

// Exception-safe query wrapper
std::vector<py::dict> query_index_with_exception_handling(py::dict params) {
    try {
        return query_index_safe(params);
    } catch (const std::exception& e) {
        // Map C++ exceptions to Python exceptions
        PyErr_SetString(PyExc_RuntimeError, e.what());
        py::throw_error_already_set();
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Unknown C++ error in query_index");
        py::throw_error_already_set();
    }
}

// Populate InMemoryIndex from syslog-format log files
int populate_from_log_files(const std::string& log_dir) {
    int total_count = 0;

    // Read app1.log
    std::string app_log = log_dir + "/app1.log";
    std::ifstream app_file(app_log);

    if (app_file.is_open()) {
        std::string line;
        while (std::getline(app_file, line)) {
            if (line.empty()) continue;

            // Parse syslog line: "Jan 15 10:30:45 host app.cpp INFO User logged in"
            std::istringstream iss(line);
            std::string month_str, day_str, time_str, host, file, level, message;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level >> message)) {
                continue;
            }

            // Extract service from filename (remove .cpp extension)
            size_t dot_pos = file.find(".cpp");
            std::string service = (dot_pos != std::string::npos) ? file.substr(0, dot_pos) : file;

            // Create LogEntry — raw_level is the string like "INFO", "ERROR"
            log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
                0,  // timestamp_ns (will be 0 for now, same as C++ ingestion script)
                level,
                file,
                service,
                host,
                message
            );

            g_index.Insert(entry);
            total_count++;
        }
        app_file.close();
    }

    // Read system.log
    std::string sys_log = log_dir + "/system.log";
    std::ifstream sys_file(sys_log);

    if (sys_file.is_open()) {
        std::string line;
        while (std::getline(sys_file, line)) {
            if (line.empty()) continue;

            std::istringstream iss(line);
            std::string month_str, day_str, time_str, host, file, level, message;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level >> message)) {
                continue;
            }

            // Extract service from filename
            size_t dot_pos = file.find(".cpp");
            std::string service = (dot_pos != std::string::npos) ? file.substr(0, dot_pos) : file;

            // Create LogEntry — raw_level is the string like "INFO", "ERROR"
            log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
                0,  // timestamp_ns
                level,
                file,
                service,
                host,
                message
            );

            g_index.Insert(entry);
            total_count++;
        }
        sys_file.close();
    }

    return total_count;
}

// Explicit destructor suppression (RAII — global instance)
~log_analyzer::InMemoryIndex() {
}

// Index size accessor
size_t index_size() {
    return g_index.GetSize();
}

// Exception-safe wrapper for index_size
py::dict index_size_with_error_handling() {
    try {
        size_t size = index_size();
        return py::dict("size"_a = size);
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Error getting index size");
        py::throw_error_already_set();
        return py::dict();
    }
}

// Exception-safe wrapper for populate_from_log_files
int populate_from_log_files_with_error_handling(const std::string& log_dir) {
    try {
        return populate_from_log_files(log_dir);
    } catch (const std::exception& e) {
        PyErr_SetString(PyExc_RuntimeError, e.what());
        py::throw_error_already_set();
        return -1;
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Unknown error in populate_from_log_files");
        py::throw_error_already_set();
        return -1;
    }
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

} // anonymous namespace

// Expose InMemoryIndex size
size_t index_size() {
    return g_index.GetSize();
}

// Exception-safe wrapper for index_size
py::dict index_size_safe() {
    try {
        size_t size = index_size();
        return py::dict("size"_a = size);
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Error getting index size");
        py::throw_error_already_set();
        return py::dict();
    }
}

// Exception-safe wrapper for populate_from_log_files
int populate_from_log_files_safe(const std::string& log_dir) {
    try {
        return populate_from_log_files(log_dir);
    } catch (const std::exception& e) {
        PyErr_SetString(PyExc_RuntimeError, e.what());
        py::throw_error_already_set();
        return -1;
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Unknown error in populate_from_log_files");
        py::throw_error_already_set();
        return -1;
    }
}

// Populate InMemoryIndex from syslog-format log files
int populate_from_log_files(const std::string& log_dir) {
    int total_count = 0;

    // Read app1.log
    std::string app_log = log_dir + "/app1.log";
    std::ifstream app_file(app_log);

    if (app_file.is_open()) {
        std::string line;
        while (std::getline(app_file, line)) {
            if (line.empty()) continue;

            // Parse syslog line: "Jan 15 10:30:45 host app.cpp INFO User logged in"
            std::istringstream iss(line);
            std::string month_str, day_str, time_str, host, file, level, message;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level >> message)) {
                continue;
            }

            // Extract service from filename (remove .cpp extension)
            size_t dot_pos = file.find(".cpp");
            std::string service = (dot_pos != std::string::npos) ? file.substr(0, dot_pos) : file;

            // Create LogEntry — raw_level is the string like "INFO", "ERROR"
            log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
                0,  // timestamp_ns (will be 0 for now, same as C++ ingestion script)
                level,
                file,
                service,
                host,
                message
            );

            g_index.Insert(entry);
            total_count++;
        }
        app_file.close();
    }

    // Read system.log
    std::string sys_log = log_dir + "/system.log";
    std::ifstream sys_file(sys_log);

    if (sys_file.is_open()) {
        std::string line;
        while (std::getline(sys_file, line)) {
            if (line.empty()) continue;

            std::istringstream iss(line);
            std::string month_str, day_str, time_str, host, file, level, message;

            if (!(iss >> month_str >> day_str >> time_str >> host >> file >> level >> message)) {
                continue;
            }

            // Extract service from filename
            size_t dot_pos = file.find(".cpp");
            std::string service = (dot_pos != std::string::npos) ? file.substr(0, dot_pos) : file;

            // Create LogEntry — raw_level is the string like "INFO", "ERROR"
            log_analyzer::LogEntry entry = log_analyzer::LogEntry::CreateFromRaw(
                0,  // timestamp_ns
                level,
                file,
                service,
                host,
                message
            );

            g_index.Insert(entry);
            total_count++;
        }
        sys_file.close();
    }

    return total_count;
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
