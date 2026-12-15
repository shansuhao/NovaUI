.nv-expander {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-expander:hover { background: var(--surface-hover); }
.nv-expander:pressed { background: var(--surface-pressed); }
.nv-expander:focused { border-color: var(--border-focus); }
.nv-expander:disabled { opacity: 0.48; }
.nv-expander.empty { color: var(--text-secondary); }
.nv-expander.error { border-color: var(--danger); }