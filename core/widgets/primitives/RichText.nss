.nv-rich-text {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-rich-text:hover { background: var(--surface-hover); }
.nv-rich-text:pressed { background: var(--surface-pressed); }
.nv-rich-text:focused { border-color: var(--border-focus); }
.nv-rich-text:disabled { opacity: 0.48; }
.nv-rich-text.empty { color: var(--text-secondary); }
.nv-rich-text.error { border-color: var(--danger); }