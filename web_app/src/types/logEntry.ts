// Shared LogEntry type used across all components.
// Centralized so components never redefine LogEntryView locally.

export type LogLevel =
  | "UNKNOWN"
  | "TRACE"
  | "DEBUG"
  | "INFO"
  | "WARN"
  | "ERROR"
  | "CRITICAL"
  | "FATAL";

export interface LogEntryView {
  timestamp: string;
  log_level: LogLevel;
  source_file: string;
  service_name: string;
  hostname: string;
  message: string;
  raw_log_level: string;
}

export interface LogsResponse {
  logs: LogEntryView[];
  count: number;
  limit: number;
  page: number;
  total_pages: number;
}

export interface StreamParams {
  start_time?: string | null;
  end_time?: string | null;
  log_level?: LogLevel | null;
  service_name?: string | null;
  limit?: number;
  page?: number;
  page_size?: number;
  sort_by?: string | null;
  sort_order?: "asc" | "desc";
  text_query?: string | null;
}
