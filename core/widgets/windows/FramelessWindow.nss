.nv-frameless-window {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-frameless-window:hover { background: var(--surface-hover); }
.nv-frameless-window:pressed { background: var(--surface-pressed); }
.nv-frameless-window:focused { border-color: var(--border-focus); }
.nv-frameless-window:disabled { opacity: 0.48; }
.nv-frameless-window.empty { color: var(--text-secondary); }
.nv-frameless-window.error { border-color: var(--danger); }