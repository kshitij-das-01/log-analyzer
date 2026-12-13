// Search filters — level and service dropdowns with text search.
// Uses useCallback (properly imported) and a lookup map for level options.

import { useCallback } from "react";
import { LogLevel } from "@/types/logEntry";

const LOG_LEVEL_OPTIONS: LogLevel[] = [
  "TRACE", "DEBUG", "INFO", "WARN", "ERROR", "CRITICAL", "FATAL", "UNKNOWN",
];

interface SearchFiltersProps {
  logLevel: LogLevel | null;
  serviceName: string | null;
  textQuery: string | null;
  onLogLevelChange: (level: LogLevel | null) => void;
  onServiceNameChange: (name: string | null) => void;
  onTextQueryChange: (query: string | null) => void;
}

export function SearchFilters({
  logLevel,
  serviceName,
  textQuery,
  onLogLevelChange,
  onServiceNameChange,
  onTextQueryChange,
}: SearchFiltersProps) {
  const handleLevelChange = useCallback((e: React.ChangeEvent<HTMLSelectElement>) => {
    onLogLevelChange((e.target.value as LogLevel) || null);
  }, [onLogLevelChange]);

  const handleServiceChange = useCallback((e: React.ChangeEvent<HTMLInputElement>) => {
    onServiceNameChange(e.target.value || null);
  }, [onServiceNameChange]);

  const handleQueryChange = useCallback((e: React.ChangeEvent<HTMLInputElement>) => {
    onTextQueryChange(e.target.value || null);
  }, [onTextQueryChange]);

  return (
    <div className="flex flex-wrap items-center gap-4 p-4 bg-white border-b border-primary-200">
      <div className="flex items-center gap-2">
        <label className="text-xs font-medium text-primary-500 uppercase tracking-wider">Level</label>
        <select
          value={logLevel ?? ""}
          onChange={handleLevelChange}
          className="input w-32"
        >
          <option value="">All levels</option>
          {LOG_LEVEL_OPTIONS.map((level) => (
            <option key={level} value={level}>
              {level}
            </option>
          ))}
        </select>
      </div>

      <div className="flex items-center gap-2">
        <label className="text-xs font-medium text-primary-500 uppercase tracking-wider">Service</label>
        <input
          type="text"
          placeholder="Filter by service…"
          value={serviceName ?? ""}
          onChange={handleServiceChange}
          className="input w-32"
        />
      </div>

      <div className="flex items-center gap-2 flex-1 max-w-md">
        <label className="text-xs font-medium text-primary-500 uppercase tracking-wider">Search</label>
        <input
          type="text"
          placeholder="Search message…"
          value={textQuery ?? ""}
          onChange={handleQueryChange}
          className="input flex-1"
        />
      </div>
    </div>
  );
}
