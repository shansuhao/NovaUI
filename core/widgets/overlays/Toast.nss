.nv-toast {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-toast:hover { background: var(--surface-hover); }
.nv-toast:pressed { background: var(--surface-pressed); }
.nv-toast:focused { border-color: var(--border-focus); }
.nv-toast:disabled { opacity: 0.48; }
.nv-toast.empty { color: var(--text-secondary); }
.nv-toast.error { border-color: var(--danger); }