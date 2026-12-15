.nv-global-hotkey {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-global-hotkey:hover { background: var(--surface-hover); }
.nv-global-hotkey:pressed { background: var(--surface-pressed); }
.nv-global-hotkey:focused { border-color: var(--border-focus); }
.nv-global-hotkey:disabled { opacity: 0.48; }
.nv-global-hotkey.empty { color: var(--text-secondary); }
.nv-global-hotkey.error { border-color: var(--danger); }