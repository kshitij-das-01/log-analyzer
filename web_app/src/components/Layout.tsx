// Page layout wrapper — consistent header and content area.

import { PropsWithChildren } from "react";

interface LayoutProps {
  title?: string;
}

export function Layout({ title = "Log Analyzer", children }: PropsWithChildren<LayoutProps>) {
  return (
    <div className="min-h-screen bg-primary-50">
      <header className="border-b border-primary-200 bg-white">
        <div className="max-w-7xl mx-auto px-4 py-4 flex items-center justify-between">
          <div className="flex items-center gap-3">
            <div className="w-8 h-8 rounded-lg bg-primary-600 flex items-center justify-center text-white font-bold">
              L
            </div>
            <h1 className="text-xl font-bold text-primary-900 tracking-tight">{title}</h1>
          </div>
          <div className="flex items-center gap-4">
            <a
              href="/"
              className="btn-outline px-3 py-1.5 text-sm"
            >
              Logs
            </a>
            <a
              href="/dashboard"
              className="btn-primary px-3 py-1.5 text-sm"
            >
              Dashboard
            </a>
          </div>
        </div>
      </header>

      <main className="max-w-7xl mx-auto px-4 py-6">
        {children}
      </main>
    </div>
  );
}
