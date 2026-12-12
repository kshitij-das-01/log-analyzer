// Custom hook for querying log data.
// Handles loading, error, and empty states declaratively.

import { useState, useCallback, useEffect } from "react";
import { logApi } from "@/services/logApi";
import { LogEntryView, LogsResponse, StreamParams } from "@/types/logEntry";

interface UseLogQueryResult {
  logs: LogEntryView[];
  loading: boolean;
  error: string | null;
  count: number;
  totalPages: number;
  page: number;
  refetch: (nextParams?: Partial<StreamParams>) => Promise<void>;
  setPage: (page: number) => void;
}

export function useLogQuery(initialParams: StreamParams): UseLogQueryResult {
  const [logs, setLogs] = useState<LogEntryView[]>([]);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const [count, setCount] = useState(0);
  const [totalPages, setTotalPages] = useState(1);
  const [page, setPageState] = useState(initialParams.page ?? 1);
  const [params, setParams] = useState<StreamParams>({ ...initialParams, page: initialParams.page ?? 1 });

  const fetchLogs = useCallback(async (nextParams?: Partial<StreamParams>) => {
    if (nextParams) {
      setParams((prev) => ({ ...prev, ...nextParams, page: nextParams.page ?? prev.page }));
    }

    setLoading(true);
    setError(null);

    try {
      const response: LogsResponse = await logApi.fetchLogs(params);
      setLogs(response.logs);
      setCount(response.count);
      setTotalPages(response.total_pages);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to load logs");
      setLogs([]);
    } finally {
      setLoading(false);
    }
  }, [params]);

  useEffect(() => {
    fetchLogs();
  }, [fetchLogs]);

  const setPage = (nextPage: number) => {
    setPageState(nextPage);
    fetchLogs({ page: nextPage });
  };

  const refetch = useCallback(async (nextParams?: Partial<StreamParams>) => {
    await fetchLogs(nextParams);
  }, [fetchLogs]);

  return {
    logs,
    loading,
    error,
    count,
    totalPages,
    page,
    refetch,
    setPage,
  };
}
