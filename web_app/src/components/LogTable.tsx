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

export const LogTable: React.FC<{ entries: LogEntryView[] }> = ({ entries }) => {
  return (
    <table className="w-full rounded-lg border border-gray-200 shadow-sm">
      <thead className="bg-gray-50">
        <tr>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Timestamp</th>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Level</th>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Source File</th>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Service</th>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Hostname</th>
          <th className="py-3 text-left text-xs font-medium text-gray-500 uppercase tracking-wider">Message</th>
        </tr>
      </thead>
      <tbody>
        {entries.map((entry) => (
          <tr key={entry.id} className="border-b last:border-none hover:bg-gray-50">
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm font-medium text-gray-900">{entry.timestamp}</span>
            </td>
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm font-medium text-gray-900">{entry.logLevel}</span>
            </td>
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm text-gray-500">{entry.sourceFile}</span>
            </td>
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm text-gray-500">{entry.serviceName}</span>
            </td>
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm text-gray-500">{entry.hostname}</span>
            </td>
            <td className="py-3 whitespace-nowrap">
              <span className="text-sm text-gray-800 truncate">{entry.message}</span>
            </td>
          </tr>
        ))}
      </tbody>
    </table>
  );
};
