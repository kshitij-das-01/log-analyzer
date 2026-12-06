#pragma once

#include "log_analyzer/LogEntry.h"

namespace log_analyzer {

/// Apply enrichment to a LogEntry: hostname resolution, service tagging
/// @param entry LogEntry to enrich (modified in place)
void enrich_entry(LogEntry& entry);

} // namespace log_analyzer
