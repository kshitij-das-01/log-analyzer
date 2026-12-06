import React from 'react';
import { Layout } from './components/Layout';
import { LogViewPage } from './pages/LogViewPage';
import { DashboardPage } from './pages/DashboardPage';

const App: React.FC = () => {
  return (
    <Layout title="Log Analyzer">
      <div className="min-h-screen bg-gray-100">
        <nav className="border-b border-gray-200 bg-white shadow-sm">
          <div className="max-w-7xl mx-auto px-6 py-4">
            <h1 className="text-2xl font-semibold text-gray-900">Log Analyzer</h1>
          </div>
        </nav>
        <main className="max-w-7xl mx-auto px-6 py-6">
          <div className="space-y-6">
            <LogViewPage />
            <DashboardPage />
          </div>
        </main>
      </div>
    </Layout>
  );
};

export default App;
