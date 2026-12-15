.nv-list-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-list-view:hover { background: var(--surface-hover); }
.nv-list-view:pressed { background: var(--surface-pressed); }
.nv-list-view:focused { border-color: var(--border-focus); }
.nv-list-view:disabled { opacity: 0.48; }
.nv-list-view.empty { color: var(--text-secondary); }
.nv-list-view.error { border-color: var(--danger); }