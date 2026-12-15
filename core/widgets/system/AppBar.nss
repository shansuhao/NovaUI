.nv-app-bar {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-app-bar:hover { background: var(--surface-hover); }
.nv-app-bar:pressed { background: var(--surface-pressed); }
.nv-app-bar:focused { border-color: var(--border-focus); }
.nv-app-bar:disabled { opacity: 0.48; }
.nv-app-bar.empty { color: var(--text-secondary); }
.nv-app-bar.error { border-color: var(--danger); }