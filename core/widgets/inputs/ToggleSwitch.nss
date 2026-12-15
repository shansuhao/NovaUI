.nv-toggle-switch {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-toggle-switch:hover { background: var(--surface-hover); }
.nv-toggle-switch:pressed { background: var(--surface-pressed); }
.nv-toggle-switch:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-toggle-switch:disabled { opacity: 0.48; }
.nv-toggle-switch.empty { color: var(--text-secondary); }
.nv-toggle-switch.error { border-color: var(--danger); }