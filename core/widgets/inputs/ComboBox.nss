.nv-combo-box {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-combo-box:hover { background: var(--surface-hover); }
.nv-combo-box:pressed { background: var(--surface-pressed); }
.nv-combo-box:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-combo-box:disabled { opacity: 0.48; }
.nv-combo-box.empty { color: var(--text-secondary); }
.nv-combo-box.error { border-color: var(--danger); }