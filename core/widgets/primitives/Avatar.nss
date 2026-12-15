.nv-avatar {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-avatar:hover { background: var(--surface-hover); }
.nv-avatar:pressed { background: var(--surface-pressed); }
.nv-avatar:focused { border-color: var(--border-focus); }
.nv-avatar:disabled { opacity: 0.48; }
.nv-avatar.empty { color: var(--text-secondary); }
.nv-avatar.error { border-color: var(--danger); }