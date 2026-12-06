import React, { useEffect, useState } from 'react';
import { fetchDashboardStats } from '../services/logApi';

interface DashboardStats {
  total: number;
  byLevel: Record<string, number>;
  byService: Record<string, number>;
  timeRange: { start: Date | null; end: Date | null };
}

export const MetricsDashboard: React.FC = () => {
  const [stats, setStats] = useState<DashboardStats>({
    total: 0,
    byLevel: {},
    byService: {},
    timeRange: { start: null, end: null },
  });
  const [loading, setLoading] = useState<boolean>(true);

  useEffect(() => {
    fetchDashboardStats().then((dashboardStats) => {
      setStats(dashboardStats);
      setLoading(false);
    }).catch((err) => {
      console.error('Failed to fetch dashboard data:', err);
      setLoading(false);
    });
  }, []);

  if (loading) {
    return (
      <div className="py-8 text-center">
        <span className="animate-pulse flex items-center justify-center h-8 w-8 rounded-md bg-gray-100 text-gray-500">
          <svg className="h-4 w-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
            <circle cx="12" cy="12" r="10" />
            <polyline points="12 6 12 12 16 14" />
          </svg>
        </span>
        <span className="ml-3 text-sm text-gray-600">Loading dashboard stats</span>
      </div>
    );
  }

  const byLevelEntries = Object.entries(stats.byLevel).map(([level, count]) => ({
    level,
    count: Number(count),
  }));

  const byServiceEntries = Object.entries(stats.byService).map(([service, count]) => ({
    service: service || 'unknown',
    count: Number(count),
  }));

  return (
    <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6 pt-6">
      <div className="rounded-lg border border-gray-200 p-4">
        <div className="text-sm text-gray-500">Total Logs</div>
        <p className="text-2xl font-bold text-gray-900">{stats.total}</p>
      </div>

      <div className="rounded-lg border border-gray-200 p-4">
        <div className="text-sm text-gray-500">By Level</div>
        <div className="mt-2 space-y-1">
          {byLevelEntries.map((item) => (
            <div key={item.level} className="flex items-center text-sm">
              <span className="text-xs font-medium text-gray-500 capitalize">{item.level}</span>
              <span className="flex-1">{item.count}</span>
            </div>
          ))}
        </div>
      </div>

      <div className="rounded-lg border border-gray-200 p-4">
        <div className="text-sm text-gray-500">Level Distribution</div>
        <div className="mt-2 h-24 bg-gray-100 rounded-lg overflow-hidden">
          {byLevelEntries.map((item) => (
            <div key={item.level} className="h-full bg-primary-500 rounded-t" style={{ width: `${item.count / stats.total * 100}%` }} />
          ))}
        </div>
      </div>

      <div className="rounded-lg border border-gray-200 p-4">
        <div className="text-sm text-gray-500">By Service</div>
        <div className="mt-2 space-y-1">
          {byServiceEntries.map((item) => (
            <div key={item.service} className="flex items-center text-xs text-gray-500">
              <span className="w-20 truncate">{item.service || 'unknown'}</span>
              <span className="flex-1">{item.count}</span>
            </div>
          ))}
        </div>
      </div>
    </div>
  );
};
