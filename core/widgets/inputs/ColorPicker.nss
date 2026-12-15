.nv-color-picker {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-color-picker:hover { background: var(--surface-hover); }
.nv-color-picker:pressed { background: var(--surface-pressed); }
.nv-color-picker:focused { border-color: var(--border-focus); }
.nv-color-picker:disabled { opacity: 0.48; }
.nv-color-picker.empty { color: var(--text-secondary); }
.nv-color-picker.error { border-color: var(--danger); }