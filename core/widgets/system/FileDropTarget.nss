.nv-file-drop {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-file-drop:hover { background: var(--surface-hover); }
.nv-file-drop:pressed { background: var(--surface-pressed); }
.nv-file-drop:focused { border-color: var(--border-focus); }
.nv-file-drop:disabled { opacity: 0.48; }
.nv-file-drop.empty { color: var(--text-secondary); }
.nv-file-drop.error { border-color: var(--danger); }