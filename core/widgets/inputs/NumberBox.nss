.nv-number-box {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-number-box:hover { background: var(--surface-hover); }
.nv-number-box:pressed { background: var(--surface-pressed); }
.nv-number-box:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-number-box:disabled { opacity: 0.48; }
.nv-number-box.empty { color: var(--text-secondary); }
.nv-number-box.error { border-color: var(--danger); }