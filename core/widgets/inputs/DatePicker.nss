.nv-date-picker {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-date-picker:hover { background: var(--surface-hover); }
.nv-date-picker:pressed { background: var(--surface-pressed); }
.nv-date-picker:focused { border-color: var(--border-focus); }
.nv-date-picker:disabled { opacity: 0.48; }
.nv-date-picker.empty { color: var(--text-secondary); }
.nv-date-picker.error { border-color: var(--danger); }