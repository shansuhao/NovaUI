.nv-status-bar {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-status-bar:hover { background: var(--surface-hover); }
.nv-status-bar:pressed { background: var(--surface-pressed); }
.nv-status-bar:focused { border-color: var(--border-focus); }
.nv-status-bar:disabled { opacity: 0.48; }
.nv-status-bar.empty { color: var(--text-secondary); }
.nv-status-bar.error { border-color: var(--danger); }