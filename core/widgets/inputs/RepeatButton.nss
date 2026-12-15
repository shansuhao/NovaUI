.nv-repeat-btn {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-repeat-btn:hover { background: var(--surface-hover); }
.nv-repeat-btn:pressed { background: var(--surface-pressed); }
.nv-repeat-btn:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-repeat-btn:disabled { opacity: 0.48; }
.nv-repeat-btn.empty { color: var(--text-secondary); }
.nv-repeat-btn.error { border-color: var(--danger); }