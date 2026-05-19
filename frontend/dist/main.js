"use strict";
// ==================== КОНСТАНТЫ ====================
const API_URL = "/api/metrics";
const POLL_MS = 1000;
// ==================== DOM ====================
const appElement = document.getElementById("app");
if (!appElement)
    throw new Error("Root element #app was not found");
const app = appElement;
const state = {
    loading: true,
    error: null,
    data: null,
    lastUpdated: null,
};
// ==================== УТИЛИТЫ ====================
function formatUptime(totalSeconds) {
    const sec = Math.max(0, Math.floor(totalSeconds));
    const days = Math.floor(sec / 86400);
    const hours = Math.floor((sec % 86400) / 3600);
    const minutes = Math.floor((sec % 3600) / 60);
    const seconds = sec % 60;
    const parts = [];
    if (days > 0)
        parts.push(`${days}d`);
    if (hours > 0 || parts.length > 0)
        parts.push(`${hours}h`);
    if (minutes > 0 || parts.length > 0)
        parts.push(`${minutes}m`);
    parts.push(`${seconds}s`);
    return parts.join(" ");
}
function formatNumber(value) {
    return new Intl.NumberFormat("en-US", {
        maximumFractionDigits: 1,
    }).format(value);
}
function formatKB(kb) {
    return new Intl.NumberFormat("en-US", {
        maximumFractionDigits: 0,
    }).format(kb);
}
function escapeHtml(value) {
    return value
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;");
}
function fixedWidth(str, len) {
    return str.padEnd(len).substring(0, len);
}
/** Прогресс-бар шириной width символов */
function makeBar(pct, width) {
    const clamped = Math.min(100, Math.max(0, pct));
    const filled = Math.round((clamped / 100) * width);
    const empty = width - filled;
    const bar = "█".repeat(filled) + "░".repeat(empty);
    return `<span class="htop-bar">${bar}</span>`;
}
// ==================== ПОЛУЧЕНИЕ ДАННЫХ ====================
async function fetchMetrics(signal) {
    const response = await fetch(API_URL, {
        method: "GET",
        cache: "no-store",
        signal,
    });
    if (!response.ok) {
        throw new Error(`API error: ${response.status} ${response.statusText}`);
    }
    return (await response.json());
}
function render() {
    const data = state.data;
    const statusHtml = state.loading
        ? `<span class="htop-status">[ LOADING ... ]</span>`
        : state.error
            ? `<span class="htop-status error">[ ERROR: ${escapeHtml(state.error)} ]</span>`
            : `<span class="htop-status">[ OK ]  updated: ${state.lastUpdated ? state.lastUpdated.toLocaleTimeString() : "--"}</span>`;
    const cpuPct = data?.cpu_usage_percent ?? 0;
    const mem = data?.memory;
    const memPct = mem?.used_percent ?? 0;
    const memDetail = mem
        ? `total: ${formatKB(mem.total_kb)}K  used: ${formatKB(mem.used_kb)}K  avail: ${formatKB(mem.available_kb)}K`
        : "";
    // Сводка (без сдвигов)
    const summaryRows = [
        `CPU:    ${makeBar(cpuPct, 60)} ${formatNumber(cpuPct)}%`,
        `Mem:    ${makeBar(memPct, 60)} ${formatNumber(memPct)}%`,
        `       ${memDetail}`,
        `Load:   1m:${data?.load_avg_1?.toFixed(2) ?? "?"}  5m:${data?.load_avg_5?.toFixed(2) ?? "?"}  15m:${data?.load_avg_15?.toFixed(2) ?? "?"}`,
        `Uptime: ${data ? formatUptime(data.uptime_sec) : "--"}  Cores: ${data?.cpu_cores?.length ?? 0}  Tasks: ${data?.processes?.length ?? 0}`,
    ];
    const summaryHtml = `<pre class="htop-summary">${summaryRows.join("\n")}</pre>`;
    // Ядра
    let cpuCoresHtml = "";
    if (data?.cpu_cores && data.cpu_cores.length > 0) {
        const coreBars = data.cpu_cores.map(core => {
            const pct = core.usage_percent;
            return `Core ${String(core.core_id).padStart(2)}: ${makeBar(pct, 30)} ${formatNumber(pct)}%`;
        });
        cpuCoresHtml = `<div class="htop-section"><span class="htop-label">Per-CPU:</span>\n${coreBars.join("\n")}</div>`;
    }
    // Процессы (все)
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
        <span class="htop-title">PC Monitor (htop style)</span>
        ${statusHtml}
      </div>
      ${summaryHtml}
      ${cpuCoresHtml}
      ${processesHtml}
    </div>
  `;
}
// ==================== ЦИКЛ ОБНОВЛЕНИЯ ====================
async function refresh() {
    state.loading = true;
    render();
    const controller = new AbortController();
    const timeoutId = window.setTimeout(() => controller.abort(), 5000);
    try {
        const metrics = await fetchMetrics(controller.signal);
        state.data = metrics;
        state.error = null;
        state.lastUpdated = new Date();
    }
    catch (error) {
        state.error =
            error instanceof Error ? error.message : "Unknown error while loading metrics";
    }
    finally {
        window.clearTimeout(timeoutId);
        state.loading = false;
        render();
        window.setTimeout(() => {
            void refresh();
        }, POLL_MS);
    }
}
// ==================== ПЕРВЫЙ ЗАПУСК ====================
render();
void refresh();
