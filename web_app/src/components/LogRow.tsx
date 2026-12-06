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

export const LogRow: React.FC<{ entry: LogEntryView }> = ({ entry }) => {
  return (
    <tr className="border-b last:border-none hover:bg-gray-50">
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
  );
};
