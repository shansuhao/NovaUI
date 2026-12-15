.nv-range-slider {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-range-slider:hover { background: var(--surface-hover); }
.nv-range-slider:pressed { background: var(--surface-pressed); }
.nv-range-slider:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-range-slider:disabled { opacity: 0.48; }
.nv-range-slider.empty { color: var(--text-secondary); }
.nv-range-slider.error { border-color: var(--danger); }