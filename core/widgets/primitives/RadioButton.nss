/* RadioButton 7-State Semantic Stylesheet */
RadioButton {
    height: 28px;
    padding: 0px 4px;
    gap: 8px;
    border-radius: 6px;
    background: transparent;
    border-width: 1px;
    border-color: transparent;
    color: var(--text-primary);
    font-size: 13px;
    align-items: center;
    transition: background 120ms ease-out;
}
RadioButton:hover { background: var(--surface-hover); }
RadioButton:pressed { background: var(--surface-pressed); }
RadioButton:focused { border-color: var(--border-focus); border-width: 1.5px; }
RadioButton:disabled { opacity: 0.45; color: var(--text-disabled); }
RadioButton.error { border-color: var(--danger); color: var(--danger); }
