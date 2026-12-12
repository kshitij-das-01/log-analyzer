// Metrics dashboard — aggregated stats with loading/empty states.
// Uses a lookup map for level badge colors instead of conditionals.

import { useState, useEffect } from "react";
import { logApi } from "@/services/logApi";

const LEVEL_ORDER: string[] = ["TRACE", "DEBUG", "INFO", "WARN", "ERROR", "CRITICAL", "FATAL", "UNKNOWN"];

const LEVEL_COLORS: Record<string, string> = {
  TRACE: "bg-level-trace/10 text-level-trace",
  DEBUG: "bg-level-debug/10 text-level-debug",
  INFO: "bg-level-info/10 text-level-info",
  WARN: "bg-level-warn/10 text-level-warn",
  ERROR: "bg-level-error/10 text-level-error",
  CRITICAL: "bg-level-critical/10 text-level-critical",
  FATAL: "bg-level-fatal/10 text-level-fatal",
  UNKNOWN: "bg-level-unknown/10 text-level-unknown",
};

interface MetricCardProps {
  label: string;
  value: number | string;
}

function MetricCard({ label, value }: MetricCardProps) {
  return (
    <div className="card">
      <div className="text-xs font-medium text-primary-500 uppercase tracking-wider mb-1">{label}</div>
      <div className="text-2xl font-bold text-primary-900">{value}</div>
    </div>
  );
}

interface LevelChipProps {
  level: string;
  count: number;
}

function LevelChip({ level, count }: LevelChipProps) {
  const style = LEVEL_COLORS[level] ?? LEVEL_COLORS.UNKNOWN;
  return (
    <div className={`flex items-center gap-2 px-3 py-1.5 rounded-md text-sm ${style}`}>
      <span className="font-semibold capitalize">{level}</span>
      <span className="font-mono font-bold">{count}</span>
    </div>
  );
}

interface MetricsDashboardProps {
  timeRange?: string;
}

export function MetricsDashboard({ timeRange = "1h" }: MetricsDashboardProps) {
  const [metrics, setMetrics] = useState<{
    time_range: string;
    total_logs: number;
    levels: Record<string, number>;
    services: Record<string, number>;
    time_buckets: Array<Record<string, unknown>>;
  } | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    setLoading(true);
    logApi.fetchDashboardStats(timeRange)
      .then(setMetrics)
      .catch((err) => setError(err instanceof Error ? err.message : "Failed to load metrics"))
      .finally(() => setLoading(false));
  }, [timeRange]);

  if (loading) {
    return (
      <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4">
        {[1, 2, 3, 4].map((i) => (
          <div key={i} className="card animate-pulse">
            <div className="h-4 bg-primary-200 rounded w-3/4 mb-2" />
            <div className="h-8 bg-primary-200 rounded w-full" />
          </div>
        ))}
      </div>
    );
  }

  if (error) {
    return (
      <div className="card">
        <div className="flex items-center gap-3 text-red-600">
          <svg className="w-5 h-5" fill="currentColor" viewBox="0 0 20 20">
            <path fillRule="evenodd" d="M18 10a8 8 0 11-16 0 8 8 0 0116 0zm-7-4a1 1 0 11-2 0 1 1 0 012 0zM9 9a1 1 0 000 2v3a1 1 0 001 1h1a1 1 0 100-2v-3a1 1 0 00-1-1H9z" clipRule="evenodd" />
          </svg>
          {error}
        </div>
      </div>
    );
  }

  if (!metrics) {
    return null;
  }

  const sortedLevels = Object.entries(metrics.levels)
    .sort(([a], [b]) => LEVEL_ORDER.indexOf(a) - LEVEL_ORDER.indexOf(b));

  return (
    <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4">
      <MetricCard label="Total Logs" value={metrics.total_logs} />
      <MetricCard label="Services" value={Object.keys(metrics.services).length} />
      <MetricCard label="Time Range" value={metrics.time_range} />
      <MetricCard label="Levels" value={sortedLevels.length} />

      <div className="card lg:col-span-2">
        <div className="flex flex-wrap gap-2">
          {sortedLevels.map(([level, count]) => (
            <LevelChip key={level} level={level} count={count} />
          ))}
        </div>
      </div>
    </div>
  );
}
