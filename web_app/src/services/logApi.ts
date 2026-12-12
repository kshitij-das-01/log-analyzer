// API service layer — all HTTP calls to the FastAPI backend.
// Vite proxies /api -> http://localhost:8000 (see vite.config.ts).

import { LogsResponse, StreamParams } from "@/types/logEntry";

const API_BASE = "/api";

async function request<T>(path: string, params?: Record<string, string | number | boolean | undefined | null>): Promise<T> {
  const search = new URLSearchParams();
  if (params) {
    for (const [key, value] of Object.entries(params)) {
      if (value !== undefined && value !== null && value !== "") {
        search.append(key, String(value));
      }
    }
  }
  const url = `${API_BASE}${path}${search.toString() ? `?${search.toString()}` : ""}`;
  const res = await fetch(url);
  if (!res.ok) {
    throw new Error(`API error ${res.status}: ${res.statusText}`);
  }
  return res.json();
}

export const logApi = {
  fetchLogs: (params?: StreamParams): Promise<LogsResponse> =>
    request<LogsResponse>("/logs/stream", {
      start_time: params?.start_time ?? undefined,
      end_time: params?.end_time ?? undefined,
      log_level: params?.log_level ?? undefined,
      service_name: params?.service_name ?? undefined,
      limit: params?.limit ?? 1000,
      page: params?.page ?? 1,
      page_size: params?.page_size ?? 50,
      sort_by: params?.sort_by ?? undefined,
      sort_order: params?.sort_order ?? "desc",
      text_query: params?.text_query ?? undefined,
    }),

  fetchDashboardStats: (timeRange: string = "1h"): Promise<{
    time_range: string;
    total_logs: number;
    levels: Record<string, number>;
    services: Record<string, number>;
    time_buckets: Array<Record<string, unknown>>;
  }> => request("/dashboard/metrics", { time_range: timeRange }),

  fetchSystemStatus: (): Promise<{
    success: boolean;
    is_initialized: boolean;
    index_size: number;
    has_real_bindings: boolean;
    data_source: string;
  }> => request("/system/status"),

  initializeSystem: (logDir?: string): Promise<{
    success: boolean;
    entries_loaded: number;
    index_size: number;
    message: string;
    method: string;
  }> => request("/system/initialize", { log_directory: logDir ?? undefined }),

  persistData: (exportPath?: string): Promise<{
    success: boolean;
    export_path: string;
    total_entries: number;
    message: string;
  }> => request("/system/persist", { export_path: exportPath ?? undefined }),

  loadData: (importPath?: string): Promise<{
    success: boolean;
    entries_loaded: number;
    message: string;
    import_format: string;
  }> => request("/system/load", { import_path: importPath ?? undefined }),
};
