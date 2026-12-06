import React, { useEffect, useState, useCallback } from 'react';
import { fetchLogs, QueryParams } from '../services/logApi';
import { SearchFilters } from '../components/SearchFilters';
import { LogTable } from '../components/LogTable';
import { PaginationControls } from '../components/Pagination';

interface LogEntryView {
  id: string;
  timestamp: string;
  logLevel: string;
  sourceFile: string;
  serviceName: string;
  hostname: string;
  message: string;
  rawLogLevel: string;
}

export const LogViewPage: React.FC = () => {
  const [entries, setEntries] = useState<LogEntryView[]>([]);
  const [pagination, setPagination] = useState({ page: 1, pageSize: 50, total: 0, totalPages: 0 });
  const [loading, setLoading] = useState<boolean>(true);
  const [error, setError] = useState<Error | null>(null);

  const loadEntries = useCallback(async (params?: QueryParams) => {
    if (!entries.length && pagination.page === 1) {
      setLoading(true);
    }
    try {
      const result: any = await fetchLogs(params, pagination.page, 50);
      setEntries(result.entries ?? []);
      setPagination({ page: result.page ?? pagination.page, pageSize: result.pageSize ?? 50, total: result.total ?? 0, totalPages: result.totalPages ?? 0 });
      setLoading(false);
    } catch (err) {
      setError(err instanceof Error ? err : new Error('Failed to fetch logs'));
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    loadEntries();
  }, [loadEntries]);

  if (loading) {
    return (
      <div className="py-8 text-center">
        <span className="animate-pulse flex items-center justify-center h-8 w-8 rounded-md bg-gray-100 text-gray-500">
          <svg className="h-4 w-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
            <circle cx="12" cy="12" r="10" />
            <polyline points="12 6 12 12 16 14" />
          </svg>
        </span>
        <span className="ml-3 text-sm text-gray-600">Loading logs</span>
      </div>
    );
  }

  if (error) {
    return (
      <div className="py-8 text-center text-red-600">
        <span className="text-lg font-medium">Error fetching logs</span>
        <p className="mt-2">{error.message}</p>
      </div>
    );
  }

  return (
    <div className="p-6">
      <SearchFilters />
      <LogTable entries={entries} />
      <PaginationControls
        totalPages={pagination.totalPages}
        currentPage={pagination.page}
        onPageChange={() => {
          loadEntries();
        }}
      />
    </div>
  );
};
