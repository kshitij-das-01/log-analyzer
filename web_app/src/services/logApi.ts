import { LogEntry } from '../types/logEntry';

const API_BASE = '/api';

export interface QueryParams {
  start_time_ns?: number;
  end_time_ns?: number;
  log_level?: 'TRACE' | 'DEBUG' | 'INFO' | 'WARN' | 'ERROR' | 'CRITICAL' | 'FATAL';
  service_name?: string;
  text_query?: string;
  limit?: number;
}

export interface LogEntryView {
  id: string;
  timestamp: string;
  logLevel: string;
  sourceFile: string;
  serviceName: string;
  hostname: string;
  message: string;
  rawLogLevel: string;
}

export interface PaginationInfo {
  page: number;
  pageSize: number;
  total: number;
  totalPages: number;
}

export interface LogQueryResult {
  entries: LogEntryView[];
  pagination: PaginationInfo;
}

export async function fetchLogs(params?: QueryParams, page = 1, pageSize = 50): Promise<LogQueryResult> {
  const url = new URL(`${API_BASE}/logs`);
  url.searchParams.set('page', page.toString());
  url.searchParams.set('pageSize', pageSize.toString());

  if (params) {
    if (params.start_time_ns) url.searchParams.set('start_time_ns', params.start_time_ns.toString());
    if (params.end_time_ns) url.searchParams.set('end_time_ns', params.end_time_ns.toString());
    if (params.log_level) url.searchParams.set('log_level', params.log_level);
    if (params.service_name) url.searchParams.set('service_name', params.service_name);
    if (params.text_query) url.searchParams.set('text_query', params.text_query);
    if (params.limit) url.searchParams.set('limit', params.limit.toString());
  }

  const response = await fetch(url.toString());
  if (!response.ok) throw new Error('Failed to fetch logs');
  return response.json() as Promise<LogQueryResult>;
}

export async function fetchDashboardStats(): Promise<{
  total: number;
  byLevel: Record<string, number>;
  byService: Record<string, number>;
  timeRange: { start: Date | null; end: Date | null };
}> {
  const response = await fetch(`${API_BASE}/dashboard/stats`);
  if (!response.ok) throw new Error('Failed to fetch dashboard stats');
  return response.json();
}

export async function fetchLogLevelDistribution(): Promise<Record<string, number>> {
  const response = await fetch(`${API_BASE}/distribution/level`);
  if (!response.ok) throw new Error('Failed to fetch level distribution');
  return response.json();
}
