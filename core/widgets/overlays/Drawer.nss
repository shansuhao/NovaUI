.nv-drawer {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-drawer:hover { background: var(--surface-hover); }
.nv-drawer:pressed { background: var(--surface-pressed); }
.nv-drawer:focused { border-color: var(--border-focus); }
.nv-drawer:disabled { opacity: 0.48; }
.nv-drawer.empty { color: var(--text-secondary); }
.nv-drawer.error { border-color: var(--danger); }