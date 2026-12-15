.nv-tool-bar {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-tool-bar:hover { background: var(--surface-hover); }
.nv-tool-bar:pressed { background: var(--surface-pressed); }
.nv-tool-bar:focused { border-color: var(--border-focus); }
.nv-tool-bar:disabled { opacity: 0.48; }
.nv-tool-bar.empty { color: var(--text-secondary); }
.nv-tool-bar.error { border-color: var(--danger); }