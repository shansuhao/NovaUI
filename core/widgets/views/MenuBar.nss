.nv-menu-bar {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-menu-bar:hover { background: var(--surface-hover); }
.nv-menu-bar:pressed { background: var(--surface-pressed); }
.nv-menu-bar:focused { border-color: var(--border-focus); }
.nv-menu-bar:disabled { opacity: 0.48; }
.nv-menu-bar.empty { color: var(--text-secondary); }
.nv-menu-bar.error { border-color: var(--danger); }