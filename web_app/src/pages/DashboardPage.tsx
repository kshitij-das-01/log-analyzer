// Dashboard page — aggregated metrics with time-range selector.

import { useState } from "react";
import { MetricsDashboard } from "@/components/MetricsDashboard";

export function DashboardPage() {
  const [timeRange, setTimeRange] = useState("1h");

  const ranges = [
    { label: "1 hour", value: "1h" },
    { label: "24 hours", value: "24h" },
    { label: "7 days", value: "7d" },
    { label: "1 week", value: "1w" },
  ];

  return (
    <div className="space-y-6">
      <div className="flex items-center justify-between">
        <h2 className="text-lg font-semibold text-primary-900">Dashboard</h2>
        <div className="flex items-center gap-2">
          <span className="text-xs font-medium text-primary-500 uppercase tracking-wider">Range</span>
          <select
            value={timeRange}
            onChange={(e) => setTimeRange(e.target.value)}
            className="input w-32"
          >
            {ranges.map((r) => (
              <option key={r.value} value={r.value}>
                {r.label}
              </option>
            ))}
          </select>
        </div>
      </div>

      <MetricsDashboard timeRange={timeRange} />
    </div>
  );
}
