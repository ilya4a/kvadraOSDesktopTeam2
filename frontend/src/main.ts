type MemoryMetric = Record<string, unknown>;
type ProcessMetric = Record<string, unknown>;
type CpuCoreMetric = Record<string, unknown>;

interface SystemMetrics {
  cpu_usage_percent: number;
  load_avg_1: number;
  load_avg_5: number;
  load_avg_15: number;
  uptime_sec: number;
  memory?: MemoryMetric;
  cpu_cores?: CpuCoreMetric[];
  processes?: ProcessMetric[];
}

const API_URL = "/api/metrics";
const POLL_MS = 1000;



const appElement = document.getElementById("app");
if (!appElement) {
    throw new Error("Root element #app was not found");
}

const app = appElement;


type AppState = {
  loading: boolean;
  error: string | null;
  data: SystemMetrics | null;
  lastUpdated: Date | null;
};

const state: AppState = {
  loading: true,
  error: null,
  data: null,
  lastUpdated: null,
};

function formatUptime(totalSeconds: number): string {
  const sec = Math.max(0, Math.floor(totalSeconds));
  const days = Math.floor(sec / 86400);
  const hours = Math.floor((sec % 86400) / 3600);
  const minutes = Math.floor((sec % 3600) / 60);
  const seconds = sec % 60;

  const parts: string[] = [];
  if (days > 0) parts.push(`${days}d`);
  if (hours > 0 || parts.length > 0) parts.push(`${hours}h`);
  if (minutes > 0 || parts.length > 0) parts.push(`${minutes}m`);
  parts.push(`${seconds}s`);

  return parts.join(" ");
}

function formatNumber(value: number): string {
  return new Intl.NumberFormat("en-US", {
    maximumFractionDigits: 1,
  }).format(value);
}

function escapeHtml(value: string): string {
  return value
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;");
}

async function fetchMetrics(signal: AbortSignal): Promise<SystemMetrics> {
  const response = await fetch(API_URL, {
    method: "GET",
    cache: "no-store",
    signal,
  });

  if (!response.ok) {
    throw new Error(`API error: ${response.status} ${response.statusText}`);
  }

  return (await response.json()) as SystemMetrics;
}

function card(label: string, value: string, sub: string): string {
  return `
    <section class="card">
      <div class="card__label">${label}</div>
      <div class="card__value">${value}</div>
      <div class="card__sub">${sub}</div>
    </section>
  `;
}

function render(): void {
  const data = state.data;

  const statusHtml = state.loading
    ? `<strong>Loading…</strong>Requesting metrics from backend`
    : state.error
      ? `<strong class="error">Error</strong>${escapeHtml(state.error)}`
      : `<strong>Online</strong>Last update: ${
          state.lastUpdated ? state.lastUpdated.toLocaleTimeString() : "-"
        }`;

  const memoryJson = data?.memory
    ? escapeHtml(JSON.stringify(data.memory, null, 2))
    : "No memory data";

  const coresCount = data?.cpu_cores?.length ?? 0;
  const processesCount = data?.processes?.length ?? 0;

  app.innerHTML = `
    <div class="app">
      <section class="header">
        <div>
          <h1>PC Resource Monitor</h1>
          <p>Minimal WebUI for Linux backend metrics</p>
        </div>
        <div class="status">
          ${statusHtml}
        </div>
      </section>

      <section class="grid">
        ${card(
          "CPU usage",
          data ? `${formatNumber(data.cpu_usage_percent)}%` : "—",
          "Total processor load"
        )}
        ${card(
          "Load average (1m)",
          data ? formatNumber(data.load_avg_1) : "—",
          "System load"
        )}
        ${card(
          "Uptime",
          data ? formatUptime(data.uptime_sec) : "—",
          "Seconds since boot"
        )}
        ${card(
          "Processes",
          String(processesCount),
          `CPU cores: ${coresCount}`
        )}
      </section>

      <section class="panel">
        <h2>Memory snapshot</h2>
        <pre>${memoryJson}</pre>
      </section>
    </div>
  `;
}

async function refresh(): Promise<void> {
  state.loading = true;
  render();

  const controller = new AbortController();
  const timeoutId = window.setTimeout(() => controller.abort(), 5000);

  try {
    const metrics = await fetchMetrics(controller.signal);
    state.data = metrics;
    state.error = null;
    state.lastUpdated = new Date();
  } catch (error) {
    state.error =
      error instanceof Error ? error.message : "Unknown error while loading metrics";
  } finally {
    window.clearTimeout(timeoutId);
    state.loading = false;
    render();
    window.setTimeout(() => {
      void refresh();
    }, POLL_MS);
  }
}

render();
void refresh();


