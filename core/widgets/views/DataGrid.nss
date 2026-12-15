.nv-data-grid {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-data-grid:hover { background: var(--surface-hover); }
.nv-data-grid:pressed { background: var(--surface-pressed); }
.nv-data-grid:focused { border-color: var(--border-focus); }
.nv-data-grid:disabled { opacity: 0.48; }
.nv-data-grid.empty { color: var(--text-secondary); }
.nv-data-grid.error { border-color: var(--danger); }