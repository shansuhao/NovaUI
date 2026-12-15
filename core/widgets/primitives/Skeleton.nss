.nv-skeleton {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-skeleton:hover { background: var(--surface-hover); }
.nv-skeleton:pressed { background: var(--surface-pressed); }
.nv-skeleton:focused { border-color: var(--border-focus); }
.nv-skeleton:disabled { opacity: 0.48; }
.nv-skeleton.empty { color: var(--text-secondary); }
.nv-skeleton.error { border-color: var(--danger); }