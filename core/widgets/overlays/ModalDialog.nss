.nv-modal-dialog {
    background: var(--surface-1);
    color: var(--text-primary);
    border-color: var(--border-subtle);
    border-width: 1px;
    border-radius: 8px;
}
.nv-modal-dialog:hover { background: var(--surface-hover); }
.nv-modal-dialog:pressed { background: var(--surface-pressed); }
.nv-modal-dialog:focused { border-color: var(--border-focus); }
.nv-modal-dialog:disabled { opacity: 0.48; }
.nv-modal-dialog.empty { color: var(--text-secondary); }
.nv-modal-dialog.error { border-color: var(--danger); }