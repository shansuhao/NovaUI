.nv-context-menu {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-context-menu:hover { background: var(--surface-hover); }
.nv-context-menu:pressed { background: var(--surface-pressed); }
.nv-context-menu:focused { border-color: var(--border-focus); }
.nv-context-menu:disabled { opacity: 0.48; }
.nv-context-menu.empty { color: var(--text-secondary); }
.nv-context-menu.error { border-color: var(--danger); }