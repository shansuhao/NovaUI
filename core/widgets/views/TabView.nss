.nv-tab-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-tab-view:hover { background: var(--surface-hover); }
.nv-tab-view:pressed { background: var(--surface-pressed); }
.nv-tab-view:focused { border-color: var(--border-focus); }
.nv-tab-view:disabled { opacity: 0.48; }
.nv-tab-view.empty { color: var(--text-secondary); }
.nv-tab-view.error { border-color: var(--danger); }