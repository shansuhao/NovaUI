/* CheckBox 7-State Semantic Stylesheet (Default/Hover/Pressed/Focused/Disabled/Empty/Error) */
CheckBox {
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
CheckBox:hover { background: var(--surface-hover); }
CheckBox:pressed { background: var(--surface-pressed); }
CheckBox:focused { border-color: var(--border-focus); border-width: 1.5px; }
CheckBox:disabled { opacity: 0.45; color: var(--text-disabled); }
CheckBox.empty { color: var(--text-secondary); }
CheckBox.error { border-color: var(--danger); color: var(--danger); }
