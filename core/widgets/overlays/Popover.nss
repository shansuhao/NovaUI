.nv-popover {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-popover:hover { background: var(--surface-hover); }
.nv-popover:pressed { background: var(--surface-pressed); }
.nv-popover:focused { border-color: var(--border-focus); }
.nv-popover:disabled { opacity: 0.48; }
.nv-popover.empty { color: var(--text-secondary); }
.nv-popover.error { border-color: var(--danger); }