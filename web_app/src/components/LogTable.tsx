// Log entries table with loading, empty, and error states.

import { LogEntryView } from "@/types/logEntry";
import { LogRow } from "./LogRow";

interface LogTableProps {
  entries: LogEntryView[];
  loading?: boolean;
  emptyMessage?: string;
}

export function LogTable({ entries, loading = false, emptyMessage = "No log entries found" }: LogTableProps) {
  if (loading) {
    return (
      <div className="flex items-center justify-center py-8">
        <div className="flex flex-col items-center gap-2">
          <div className="w-8 h-8 border-3 border-primary-300 border-t-primary-600 rounded-full animate-spin" />
          <p className="text-sm text-primary-500">Loading logs…</p>
        </div>
      </div>
    );
  }

  if (entries.length === 0) {
    return (
      <div className="empty-state">
        <div className="w-12 h-12 rounded-full bg-primary-100 flex items-center justify-center mb-4">
          <svg className="w-6 h-6 text-primary-400" fill="none" stroke="currentColor" viewBox="0 0 24 24">
            <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={1} d="M9 12h6m-6 4h6m2 5H7a2 2 0 01-2-2V5a2 2 0 012-2h5.586a1 1 0 01.707.293l5.414 5.414a1 1 0 01.293.707V19a2 2 0 01-2 2z" />
          </svg>
        </div>
        <h3 className="text-lg font-medium text-primary-900 mb-2">{emptyMessage}</h3>
      </div>
    );
  }

  return (
    <div className="overflow-x-auto">
      <table className="log-table">
        <thead>
          <tr>
            <th className="w-[20%]">Timestamp</th>
            <th className="w-[10%]">Level</th>
            <th className="w-[20%]">Source File</th>
            <th className="w-[15%]">Service</th>
            <th className="w-[15%]">Host</th>
            <th>Message</th>
          </tr>
        </thead>
        <tbody>
          {entries.map((entry, idx) => (
            <LogRow key={idx} entry={entry} />
          ))}
        </tbody>
      </table>
    </div>
  );
}
