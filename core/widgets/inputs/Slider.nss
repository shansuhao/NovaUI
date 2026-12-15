.nv-slider {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-slider:hover { background: var(--surface-hover); }
.nv-slider:pressed { background: var(--surface-pressed); }
.nv-slider:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-slider:disabled { opacity: 0.48; }
.nv-slider.empty { color: var(--text-secondary); }
.nv-slider.error { border-color: var(--danger); }