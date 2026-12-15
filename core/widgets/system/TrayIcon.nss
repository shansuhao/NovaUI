.nv-tray-icon {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-tray-icon:hover { background: var(--surface-hover); }
.nv-tray-icon:pressed { background: var(--surface-pressed); }
.nv-tray-icon:focused { border-color: var(--border-focus); }
.nv-tray-icon:disabled { opacity: 0.48; }
.nv-tray-icon.empty { color: var(--text-secondary); }
.nv-tray-icon.error { border-color: var(--danger); }