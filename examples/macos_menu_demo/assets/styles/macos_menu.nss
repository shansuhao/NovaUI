/* ============================================================================
   NovaUI 3.0 — macOS Sonoma / Sequoia Grouped Context Menu StyleSheet (.nss)
   Zero C++ hardcoded colors: Dark & Light themes driven purely by CSS tokens!
   ============================================================================ */

:root {
    --menu-bg: rgba(28, 29, 34, 0.88);
    --menu-border: rgba(0, 0, 0, 0.58);
    --menu-rim-top: rgba(255, 255, 255, 0.24);
    --menu-rim-bottom: rgba(255, 255, 255, 0.05);
    --menu-shadow-ambient: 0px 14px 32px rgba(0, 0, 0, 0.56);
    --menu-shadow-contact: 0px 2px 6px rgba(0, 0, 0, 0.36);

    --text-primary: #F5F5F7;
    --text-secondary: rgba(235, 235, 245, 0.62);
    --text-section: rgba(235, 235, 245, 0.44);
    --text-shortcut: rgba(235, 235, 245, 0.46);
    --text-on-accent: #FFFFFF;

    --accent-hover: #0A84FF;
    --accent-press: #006CE0;
    --destructive: #FF453A;
    --destructive-hover-bg: rgba(255, 69, 58, 0.88);

    --divider-color: rgba(255, 255, 255, 0.11);
    --filter-bg: rgba(255, 255, 255, 0.08);
    --filter-border: rgba(255, 255, 255, 0.14);
    --badge-bg: rgba(255, 255, 255, 0.10);
    --badge-text: rgba(235, 235, 245, 0.72);
}

:root[theme="light"] {
    --menu-bg: rgba(247, 248, 251, 0.90);
    --menu-border: rgba(15, 23, 42, 0.14);
    --menu-rim-top: rgba(255, 255, 255, 0.92);
    --menu-rim-bottom: rgba(255, 255, 255, 0.38);
    --menu-shadow-ambient: 0px 14px 30px rgba(15, 23, 42, 0.20);
    --menu-shadow-contact: 0px 2px 6px rgba(15, 23, 42, 0.12);

    --text-primary: #1D1D1F;
    --text-secondary: rgba(29, 29, 31, 0.64);
    --text-section: rgba(29, 29, 31, 0.48);
    --text-shortcut: rgba(29, 29, 31, 0.44);
    --text-on-accent: #FFFFFF;

    --accent-hover: #007AFF;
    --accent-press: #0062CC;
    --destructive: #D70015;
    --destructive-hover-bg: rgba(215, 0, 21, 0.90);

    --divider-color: rgba(15, 23, 42, 0.09);
    --filter-bg: rgba(15, 23, 42, 0.06);
    --filter-border: rgba(15, 23, 42, 0.10);
    --badge-bg: rgba(15, 23, 42, 0.07);
    --badge-text: rgba(29, 29, 31, 0.68);
}

@keyframes menuPopIn {
    0%   { opacity: 0.0; scale: 0.96; translate-y: -4; duration: 150ms; }
    100% { opacity: 1.0; scale: 1.0;  translate-y: 0; }
}

.menu-viewport {
    padding: 22px 24px 28px 24px;
    background: transparent;
}

.menu-card {
    width: 288px;
    padding: 6px;
    border-radius: 12px;
    background: var(--menu-bg);
    border: 1px solid var(--menu-border);
    specular-rim-top: var(--menu-rim-top);
    specular-rim-bottom: var(--menu-rim-bottom);
    shadow: var(--menu-shadow-ambient), var(--menu-shadow-contact);
    backdrop-blur: 28px;
    overflow: hidden;
    gap: 1px;
}

.menu-filter-pill {
    flex-direction: row;
    align-items: center;
    height: 28px;
    padding: 0px 9px;
    margin: 2px 2px 5px 2px;
    border-radius: 7px;
    background: var(--filter-bg);
    border: 1px solid var(--filter-border);
    gap: 7px;
}

.menu-filter-icon {
    width: 13px;
    height: 13px;
    color: var(--text-secondary);
}

.menu-filter-text {
    flex-grow: 1;
    font-size: 12px;
    font-weight: 500;
    color: var(--text-primary);
}

.menu-section-header {
    flex-direction: row;
    align-items: center;
    height: 20px;
    padding: 2px 10px 0px 10px;
}

.menu-section-title {
    font-size: 10.5px;
    font-weight: 600;
    color: var(--text-section);
}

.menu-row {
    flex-direction: row;
    align-items: center;
    height: 29px;
    padding: 0px 9px;
    border-radius: 7px;
    background: transparent;
    gap: 9px;
    transition: background 95ms ease-out, scale 140ms spring(420, 28);
}

.menu-row:hover {
    background: var(--accent-hover);
}

.menu-row:selected, .menu-row.selected {
    background: var(--accent-hover);
}

.menu-row:pressed {
    background: var(--accent-press);
    scale: 0.985;
}

.menu-row.destructive:hover, .menu-row.destructive.selected {
    background: var(--destructive-hover-bg);
}

.menu-row-icon {
    width: 15px;
    height: 15px;
    flex-shrink: 0;
    color: var(--text-secondary);
    transition: color 90ms ease-out;
}

.menu-row-icon.on-accent {
    color: var(--text-on-accent);
}

.menu-row-icon.destructive {
    color: var(--destructive);
}

.menu-row-label {
    flex-grow: 1;
    flex-shrink: 1;
    font-size: 12.5px;
    font-weight: 500;
    color: var(--text-primary);
    transition: color 90ms ease-out;
}

.menu-row-label.on-accent {
    color: var(--text-on-accent);
}

.menu-row-label.destructive {
    color: var(--destructive);
}

.menu-row-shortcut {
    flex-shrink: 0;
    font-size: 11px;
    font-weight: 400;
    color: var(--text-shortcut);
    text-align: right;
}

.menu-row-shortcut.on-accent {
    color: rgba(255, 255, 255, 0.85);
}

.menu-source-badge {
    flex-shrink: 0;
    padding: 2px 6px;
    border-radius: 5px;
    background: var(--badge-bg);
}

.menu-source-badge.on-accent {
    background: rgba(255, 255, 255, 0.22);
}

.menu-source-badge-text {
    flex-shrink: 0;
    font-size: 9.5px;
    font-weight: 600;
    color: var(--badge-text);
}

.menu-source-badge-text.on-accent {
    color: #FFFFFF;
}

.menu-divider {
    height: 1px;
    margin: 4px 8px;
    background: var(--divider-color);
}

.menu-footer-hint {
    flex-direction: row;
    align-items: center;
    justify-content: space-between;
    padding: 3px 9px 2px 9px;
}

.menu-footer-text {
    font-size: 10px;
    font-weight: 500;
    color: var(--text-section);
}
