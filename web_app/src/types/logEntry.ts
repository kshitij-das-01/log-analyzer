export interface LogEntry {
  timestamp: Date | null;
  logLevel: 'TRACE' | 'DEBUG' | 'INFO' | 'WARN' | 'ERROR' | 'CRITICAL' | 'FATAL';
  sourceFile: string;
  serviceName: string;
  hostname: string;
  message: string;
  rawLogLevel: string;
}
