.nv-card {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-card:hover { background: var(--surface-hover); }
.nv-card:pressed { background: var(--surface-pressed); }
.nv-card:focused { border-color: var(--border-focus); }
.nv-card:disabled { opacity: 0.48; }
.nv-card.empty { color: var(--text-secondary); }
.nv-card.error { border-color: var(--danger); }