.nv-split-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-split-view:hover { background: var(--surface-hover); }
.nv-split-view:pressed { background: var(--surface-pressed); }
.nv-split-view:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-split-view:disabled { opacity: 0.48; }
.nv-split-view.empty { color: var(--text-secondary); }
.nv-split-view.error { border-color: var(--danger); }