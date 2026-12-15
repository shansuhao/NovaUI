.nv-tree-view {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-tree-view:hover { background: var(--surface-hover); }
.nv-tree-view:pressed { background: var(--surface-pressed); }
.nv-tree-view:focused { border-color: var(--border-focus); }
.nv-tree-view:disabled { opacity: 0.48; }
.nv-tree-view.empty { color: var(--text-secondary); }
.nv-tree-view.error { border-color: var(--danger); }