// Log viewing page — table, filters, and pagination wired through useLogQuery.

import { useState } from "react";
import { useLogQuery } from "@/hooks/useLogQuery";
import { LogTable } from "@/components/LogTable";
import { SearchFilters } from "@/components/SearchFilters";
import { Pagination } from "@/components/Pagination";
import { StreamParams } from "@/types/logEntry";

export function LogViewPage() {
  const [params, setParams] = useState<StreamParams>({
    log_level: null,
    service_name: null,
    text_query: null,
    limit: 1000,
    page: 1,
    page_size: 50,
    sort_by: undefined,
    sort_order: "desc",
    start_time: null,
    end_time: null,
  });

  const { logs, loading, error, totalPages, page, setPage, refetch } =
    useLogQuery(params);

  const handleFilterChange = (key: keyof StreamParams, value: string | null) => {
    setParams((prev) => ({ ...prev, [key]: value ?? undefined, page: 1 }));
    refetch({ [key]: value ?? undefined, page: 1 });
  };

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-lg font-semibold text-primary-900">Log View</h2>
        <button
          onClick={() => refetch()}
          className="btn-outline px-3 py-1.5 text-sm"
        >
          Refresh
        </button>
      </div>

      <SearchFilters
        logLevel={params.log_level ?? null}
        serviceName={params.service_name ?? null}
        textQuery={params.text_query ?? null}
        onLogLevelChange={(level) => handleFilterChange("log_level", level)}
        onServiceNameChange={(name) => handleFilterChange("service_name", name)}
        onTextQueryChange={(query) => handleFilterChange("text_query", query)}
      />

      <LogTable entries={logs} loading={loading} />

      {error && (
        <div className="p-4 rounded-lg bg-red-50 border border-red-200 text-red-800 text-sm">
          {error}
        </div>
      )}

      {!loading && logs.length === 0 && !error && (
        <div className="text-center py-8 text-primary-500 text-sm">
          No log entries found. Initialize the system via the API to load sample data.
        </div>
      )}

      <Pagination page={page} totalPages={totalPages} onPageChange={setPage} />
    </div>
  );
}
