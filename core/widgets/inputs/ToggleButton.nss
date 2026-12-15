.nv-toggle-btn {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 6px;
}
.nv-toggle-btn:hover { background: var(--surface-hover); }
.nv-toggle-btn:pressed { background: var(--surface-pressed); }
.nv-toggle-btn:focused { border-color: var(--border-focus); border-width: 1.5px; }
.nv-toggle-btn:disabled { opacity: 0.48; }
.nv-toggle-btn.empty { color: var(--text-secondary); }
.nv-toggle-btn.error { border-color: var(--danger); }