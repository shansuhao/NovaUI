.nv-text-box {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-text-box:hover { background: var(--surface-hover); }
.nv-text-box:pressed { background: var(--surface-pressed); }
.nv-text-box:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-text-box:disabled { opacity: 0.48; }
.nv-text-box.empty { color: var(--text-secondary); }
.nv-text-box.error { border-color: var(--danger); }