interface MemoryMetric {
  total_kb: number;
  available_kb: number;
  used_kb: number;
  used_percent: number;
}

interface CpuCoreMetric {
  core_id: number;
  usage_percent: number;
}

interface ProcessMetric {
  pid: number;
  name: string;
  state: string;
  cpu_usage_percent: number;
  memory_percent: number;
  rss_kb: number;
}

interface SystemMetrics {
  cpu_usage_percent: number;
  load_avg_1: number;
  load_avg_5: number;
  load_avg_15: number;
  uptime_sec: number;
  memory: MemoryMetric;
  cpu_cores: CpuCoreMetric[];
  processes: ProcessMetric[];
}

const API_URL = "/api/metrics";
const POLL_MS = 1000;

const appElement = document.getElementById("app");
if (!appElement) throw new Error("Root element #app was not found");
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

function formatKB(kb: number): string {
  return new Intl.NumberFormat("en-US", {
    maximumFractionDigits: 0,
  }).format(kb);
}

function escapeHtml(value: string): string {
  return value
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;");
}

function fixedWidth(str: string, len: number): string {
  return str.padEnd(len).substring(0, len);
}

function makeBar(pct: number, width: number): string {
  const clamped = Math.min(100, Math.max(0, pct));
  const filled = Math.round((clamped / 100) * width);
  const empty = width - filled;
  const bar = "█".repeat(filled) + "░".repeat(empty);
  return `<span class="htop-bar">${bar}</span>`;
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


function render(): void {
  const data = state.data;

  const statusHtml = state.loading
    ? `<span class="htop-status">[ LOADING ... ]</span>`
    : state.error
      ? `<span class="htop-status error">[ ERROR: ${escapeHtml(state.error)} ]</span>`
      : `<span class="htop-status">[ OK ]  updated: ${
          state.lastUpdated ? state.lastUpdated.toLocaleTimeString() : "--"
        }</span>`;

  const cpuPct = data?.cpu_usage_percent ?? 0;
  const mem = data?.memory;
  const memPct = mem?.used_percent ?? 0;
  const memDetail = mem
    ? `total: ${formatKB(mem.total_kb)}K  used: ${formatKB(mem.used_kb)}K  avail: ${formatKB(mem.available_kb)}K`
    : "";

  const summaryRows = [
    `CPU:    ${makeBar(cpuPct, 60)} ${formatNumber(cpuPct)}%`,
    `Mem:    ${makeBar(memPct, 60)} ${formatNumber(memPct)}%`,
    `       ${memDetail}`,
    `Load:   1m: ${data?.load_avg_1?.toFixed(2) ?? "?"}  5m: ${data?.load_avg_5?.toFixed(2) ?? "?"}  15m: ${data?.load_avg_15?.toFixed(2) ?? "?"}`,
    `Uptime: ${data ? formatUptime(data.uptime_sec) : "--"}  Cores: ${data?.cpu_cores?.length ?? 0}  Tasks: ${data?.processes?.length ?? 0}`,
  ];

  const summaryHtml = `<pre class="htop-summary">${summaryRows.join("\n")}</pre>`;

  let cpuCoresHtml = "";
  if (data?.cpu_cores && data.cpu_cores.length > 0) {
    const coreBars = data.cpu_cores.map(core => {
      const pct = core.usage_percent;
      return `Core ${String(core.core_id).padStart(2)}: ${makeBar(pct, 30)} ${formatNumber(pct)}%`;
    });
    cpuCoresHtml = `<div class="htop-section"><span class="htop-label">Per-CPU:</span>\n${coreBars.join("\n")}</div>`;
  }

  let processesHtml = "";
  if (data?.processes && data.processes.length > 0) {
    const procs = data.processes;
    const header = `  ${fixedWidth("PID", 6)} ${fixedWidth("NAME", 20)} ${fixedWidth("S", 1)} ${fixedWidth("CPU%", 6)} ${fixedWidth("MEM%", 6)} ${fixedWidth("RSS(kb)", 10)}`;
    const rows = procs.map(p => {
      const rawName = p.name.length > 20 ? p.name.substring(0, 17) + "..." : p.name;
      const safeName = escapeHtml(rawName);
      return `  ${fixedWidth(String(p.pid), 6)} ${fixedWidth(safeName, 20)} ${fixedWidth(String(p.state), 1)} ${fixedWidth(formatNumber(p.cpu_usage_percent), 6)} ${fixedWidth(formatNumber(p.memory_percent), 6)} ${fixedWidth(formatKB(p.rss_kb), 10)}`;
    });

    processesHtml = `
      <div class="htop-section">
        <span class="htop-label">Processes:</span>
        <pre class="htop-table">${header}\n${rows.join("\n")}</pre>
      </div>`;
  }

  app.innerHTML = `
    <div class="htop-main">
      <div class="htop-header">
        <span class="htop-title">PC Monitor </span>
        ${statusHtml}
      </div>
      ${summaryHtml}
      ${cpuCoresHtml}
      ${processesHtml}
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