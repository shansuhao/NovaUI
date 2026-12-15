.nv-nav-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-nav-view:hover { background: var(--surface-hover); }
.nv-nav-view:pressed { background: var(--surface-pressed); }
.nv-nav-view:focused { border-color: var(--border-focus); }
.nv-nav-view:disabled { opacity: 0.48; }
.nv-nav-view.empty { color: var(--text-secondary); }
.nv-nav-view.error { border-color: var(--danger); }