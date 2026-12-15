.nv-scroll-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-scroll-view:hover { background: var(--surface-hover); }
.nv-scroll-view:pressed { background: var(--surface-pressed); }
.nv-scroll-view:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-scroll-view:disabled { opacity: 0.48; }
.nv-scroll-view.empty { color: var(--text-secondary); }
.nv-scroll-view.error { border-color: var(--danger); }