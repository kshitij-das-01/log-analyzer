// Log row component — renders a single log entry in the table.

import { LogEntryView } from "@/types/logEntry";
import { LogBadge } from "./LogBadge";

interface LogRowProps {
  entry: LogEntryView;
}

export function LogRow({ entry }: LogRowProps) {
  return (
    <tr className="log-row group">
      <td className="font-mono text-xs text-primary-500">
        {entry.timestamp}
      </td>
      <td>
        <LogBadge level={entry.log_level} />
      </td>
      <td className="font-mono text-xs text-primary-600 truncate max-w-[200px]">
        {entry.source_file}
      </td>
      <td className="font-medium text-primary-700 text-sm">
        {entry.service_name}
      </td>
      <td className="text-xs text-primary-500">
        {entry.hostname}
      </td>
      <td className="text-primary-900 break-words">
        {entry.message}
      </td>
    </tr>
  );
}
