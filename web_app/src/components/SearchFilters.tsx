import React, { useState, useCallback } from 'react';

export interface QueryParams {
  start_time_ns?: number;
  end_time_ns?: number;
  log_level?: 'TRACE' | 'DEBUG' | 'INFO' | 'WARN' | 'ERROR' | 'CRITICAL' | 'FATAL';
  service_name?: string;
  text_query?: string;
  limit?: number;
}

export const SearchFilters: React.FC = () => {
  const [levelFilter, setLevelFilter] = useState<string>('');
  const [serviceFilter, setServiceFilter] = useState<string>('');

  const handleApply = useCallback(() => {
    console.log('Applying filters:', { level: levelFilter, service: serviceFilter });
  }, [levelFilter, serviceFilter]);

  return (
    <div className="space-y-4 pt-4">
      <div>
        <label className="block text-sm font-medium text-gray-700 mb-1">
          Log Level
        </label>
        <select
          value={levelFilter}
          onChange={(e) => setLevelFilter(e.target.value)}
          className="flex appearance-none rounded-md border-2 border-gray-300 w-full py-2.5 px-3 pr-8 focus:ring-2 focus:ring-primary-500 focus:border-primary-500 sm:text-sm"
        >
          <option value="">All Levels</option>
          <option value="TRACE">TRACE</option>
          <option value="DEBUG">DEBUG</option>
          <option value="INFO">INFO</option>
          <option value="WARN">WARN</option>
          <option value="ERROR">ERROR</option>
          <option value="CRITICAL">CRITICAL</option>
          <option value="FATAL">FATAL</option>
        </select>
      </div>

      <div>
        <label className="block text-sm font-medium text-gray-700 mb-1">
          Service Name
        </label>
        <select
          value={serviceFilter}
          onChange={(e) => setServiceFilter(e.target.value)}
          className="flex appearance-none rounded-md border-2 border-gray-300 w-full py-2.5 px-3 pr-8 focus:ring-2 focus:ring-primary-500 focus:border-primary-500 sm:text-sm"
        >
          <option value="">All Services</option>
        </select>
      </div>

      <button
        onClick={handleApply}
        className="w-full py-2.5 px-4 bg-primary-600 text-white rounded-md hover:bg-primary-700 focus:outline-none focus:ring-2 focus:ring-primary-500 focus:border-primary-500 text-sm font-medium"
      >
        Apply Filters
      </button>
    </div>
  );
};
