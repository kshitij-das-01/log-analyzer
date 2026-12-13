// Log level badge — uses a lookup map instead of switch/if-else chains.
// Colors are WCAG AA compliant against white background.

import { LogLevel } from "@/types/logEntry";

const LEVEL_COLORS: Record<LogLevel, { bg: string; text: string; border: string }> = {
  UNKNOWN:  { bg: "bg-level-unknown/10", text: "text-level-unknown", border: "border-level-unknown/30" },
  TRACE:    { bg: "bg-level-trace/10",   text: "text-level-trace",   border: "border-level-trace/30" },
  DEBUG:    { bg: "bg-level-debug/10",   text: "text-level-debug",   border: "border-level-debug/30" },
  INFO:     { bg: "bg-level-info/10",    text: "text-level-info",    border: "border-level-info/30" },
  WARN:     { bg: "bg-level-warn/10",    text: "text-level-warn",    border: "border-level-warn/30" },
  ERROR:    { bg: "bg-level-error/10",   text: "text-level-error",   border: "border-level-error/30" },
  CRITICAL: { bg: "bg-level-critical/10", text: "text-level-critical", border: "border-level-critical/30" },
  FATAL:    { bg: "bg-level-fatal/10",   text: "text-level-fatal",   border: "border-level-fatal/30" },
};

interface LogBadgeProps {
  level: LogLevel;
  className?: string;
}

export function LogBadge({ level, className }: LogBadgeProps) {
  const style = LEVEL_COLORS[level] ?? LEVEL_COLORS.UNKNOWN;

  return (
    <span
      className={`log-badge ${style.bg} ${style.text} ${style.border} ${className ?? ""}`}
      title={level}
    >
      {level}
    </span>
  );
}
