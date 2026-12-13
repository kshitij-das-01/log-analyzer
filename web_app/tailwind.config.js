/** @type {import('tailwindcss').Config} */
export default {
  content: [
    "./index.html",
    "./src/**/*.{js,ts,jsx,tsx}",
  ],
  theme: {
    extend: {
      colors: {
        // Brand primary — slate/indigo for a professional dev-tool feel
        primary: {
          50: "#f8fafc",
          100: "#f1f5f9",
          200: "#e2e8f0",
          300: "#cbd5e1",
          400: "#94a3b8",
          500: "#64748b",
          600: "#475569",
          700: "#334155",
          800: "#1e293b",
          900: "#0f172a",
          950: "#020617",
        },
        // Semantic log level colors — WCAG AA compliant on white
        level: {
          trace: "#64748b",   // slate-500
          debug: "#3b82f6",   // blue-500
          info:  "#10b981",   // emerald-500
          warn:  "#f59e0b",   // amber-500
          error: "#ef4444",   // red-500
          critical: "#dc2626", // red-600
          fatal: "#7f1d1d",   // red-900
          unknown: "#94a3b8", // slate-400
        },
      },
      fontFamily: {
        sans: ["Inter", "system-ui", "sans-serif"],
        mono: ["ui-monospace", "SFMono-Regular", "monospace"],
      },
    },
  },
  plugins: [],
}
