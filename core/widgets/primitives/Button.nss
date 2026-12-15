/* Button 7-State Semantic Stylesheet */
Button {
    height: 32px;
    padding: 0px 12px;
    border-radius: 8px;
    background: var(--surface-2);
    border-width: 1px;
    border-color: var(--border-subtle);
    specular-rim-top: var(--rim-top);
    specular-rim-bottom: var(--rim-bottom);
    color: var(--text-primary);
    font-size: 13px;
    font-weight: 500;
    align-items: center;
    justify-content: center;
    transition: background 120ms ease-out, scale 120ms spring(420, 28);
}
Button:hover { background: var(--surface-hover); }
Button:pressed { background: var(--surface-pressed); scale: 0.98; }
Button:focused { border-color: var(--border-focus); border-width: 1.5px; }
Button:disabled { opacity: 0.45; color: var(--text-disabled); }
Button.error { border-color: var(--danger); color: var(--danger); }
