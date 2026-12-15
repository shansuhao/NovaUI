.nv-tooltip {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-tooltip:hover { background: var(--surface-hover); }
.nv-tooltip:pressed { background: var(--surface-pressed); }
.nv-tooltip:focused { border-color: var(--border-focus); }
.nv-tooltip:disabled { opacity: 0.48; }
.nv-tooltip.empty { color: var(--text-secondary); }
.nv-tooltip.error { border-color: var(--danger); }