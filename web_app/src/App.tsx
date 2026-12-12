// Root application component with client-side routing.
// Routes: / (LogViewPage) and /dashboard (DashboardPage).

import { useState } from "react";
import { Layout } from "@/components/Layout";
import { LogViewPage } from "@/pages/LogViewPage";
import { DashboardPage } from "@/pages/DashboardPage";

type Route = "logs" | "dashboard";

export function App() {
  const [route, setRoute] = useState<Route>("logs");

  const nav = (
    <nav className="flex items-center gap-1 border-b border-primary-200 bg-white">
      <button
        onClick={() => setRoute("logs")}
        className={`px-6 py-3 text-sm font-medium transition-colors border-b-2 ${
          route === "logs"
            ? "border-primary-600 text-primary-600 bg-primary-50"
            : "border-transparent text-primary-500 hover:text-primary-700 hover:bg-primary-50"
        }`}
      >
        Log View
      </button>
      <button
        onClick={() => setRoute("dashboard")}
        className={`px-6 py-3 text-sm font-medium transition-colors border-b-2 ${
          route === "dashboard"
            ? "border-primary-600 text-primary-600 bg-primary-50"
            : "border-transparent text-primary-500 hover:text-primary-700 hover:bg-primary-50"
        }`}
      >
        Dashboard
      </button>
    </nav>
  );

  return (
    <Layout title="Log Analyzer">
      {nav}
      <div className="mt-6">
        {route === "logs" ? <LogViewPage /> : <DashboardPage />}
      </div>
    </Layout>
  );
}
