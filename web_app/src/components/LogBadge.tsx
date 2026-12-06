import React from 'react';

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

const levelColors: Record<string, string> = {
  TRACE: '#6B7280',
  DEBUG: '#7C3AED',
  INFO: '#10B981',
  WARN: '#F59E0B',
  ERROR: '#EF4444',
  CRITICAL: '#DC2626',
  FATAL: '#7F1D1D',
};

const levelLabels: Record<string, string> = {
  TRACE: 'TRACE',
  DEBUG: 'DEBUG',
  INFO: 'INFO',
  WARN: 'WARN',
  ERROR: 'ERROR',
  CRITICAL: 'CRITICAL',
  FATAL: 'FATAL',
};

export const LogBadge: React.FC<{ level: string; className?: string }> = ({ level, className }) => {
  const color = levelColors[level] || '#6B7280';
  const label = levelLabels[level] || level;
  
  return (
    <span
      className="inline-flex items-center rounded-full px-2 py-0.5 text-xs font-medium transition-colors focus:outline-none focus:ring-2 focus:ring-offset-2"
      style={{ backgroundColor: color, color: '#fff' }}
      aria-label={level}
      title={level}
    >
      {label}
    </span>
  );
};

LogBadge.defaultProps = {
  className: '',
};
