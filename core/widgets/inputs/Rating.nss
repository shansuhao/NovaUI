.nv-rating {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-rating:hover { background: var(--surface-hover); }
.nv-rating:pressed { background: var(--surface-pressed); }
.nv-rating:focused { border-color: var(--border-focus); }
.nv-rating:disabled { opacity: 0.48; }
.nv-rating.empty { color: var(--text-secondary); }
.nv-rating.error { border-color: var(--danger); }