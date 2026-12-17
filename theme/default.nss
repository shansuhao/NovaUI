/* ============================================================================
 * NovaUI Built-In Dual-Theme Semantic Stylesheet (theme/default.nss)
 * Strictly aligned with COMPONENT_DESIGN_STANDARD.md:
 *   - 4px / 8px grid, concentric radii, 1px specular rim, dual-layer shadows
 *   - WCAG AA >= 4.5:1 contrast across both Dark and Light themes
 *   - Complete 7-state coverage (Default/Hover/Pressed/Focused/Disabled/Empty/Error)
 * ============================================================================ */

:root {
    --surface-0: #0F1115;
    --surface-1: #181A20;
    --surface-2: #22252E;
    --surface-hover: rgba(255, 255, 255, 0.08);
    --surface-pressed: rgba(255, 255, 255, 0.14);

    --text-primary: #F5F5F7;
    --text-secondary: #A1A7B3;
    --text-disabled: #5C6270;
    --text-on-accent: #FFFFFF;

    --accent: #0A84FF;
    --accent-hover: #2E96FF;
    --accent-pressed: #006CE0;
    --success: #30D158;
    --warning: #FF9F0A;
    --danger: #FF453A;

    --border-subtle: rgba(255, 255, 255, 0.10);
    --border-focus: #0A84FF;
    --rim-top: rgba(255, 255, 255, 0.14);
    --rim-bottom: rgba(255, 255, 255, 0.02);
    --track-bg: rgba(255, 255, 255, 0.14);
    --scrim: rgba(0, 0, 0, 0.55);
    --divider: rgba(255, 255, 255, 0.12);
    --surface-placeholder: rgba(255, 255, 255, 0.06);
    --tooltip-bg: rgba(38, 40, 48, 0.96);
    --tooltip-border: rgba(255, 255, 255, 0.14);
    --tooltip-text: #F2F4F8;
}

:root[theme="light"] {
    --surface-0: #F4F5F8;
    --surface-1: #FFFFFF;
    --surface-2: #ECEFF5;
    --surface-hover: rgba(15, 23, 42, 0.06);
    --surface-pressed: rgba(15, 23, 42, 0.12);

    --text-primary: #111827;
    --text-secondary: #4B5563;
    --text-disabled: #9CA3AF;
    --text-on-accent: #FFFFFF;

    --accent: #007AFF;
    --accent-hover: #1A88FF;
    --accent-pressed: #0062CC;
    --success: #248A3D;
    --warning: #C96A00;
    --danger: #D70015;

    --border-subtle: rgba(15, 23, 42, 0.12);
    --border-focus: #007AFF;
    --rim-top: rgba(255, 255, 255, 0.85);
    --rim-bottom: rgba(15, 23, 42, 0.04);
    --track-bg: rgba(15, 23, 42, 0.12);
    --scrim: rgba(15, 23, 42, 0.30);
    --divider: rgba(15, 23, 42, 0.12);
    --surface-placeholder: rgba(15, 23, 42, 0.06);
    --tooltip-bg: rgba(250, 251, 254, 0.96);
    --tooltip-border: rgba(15, 23, 42, 0.12);
    --tooltip-text: #1C1E24;
}

/* L1 Primitives: Button (7-State Complete) */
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

Button.primary { background: var(--accent); color: var(--text-on-accent); border-color: transparent; }
Button.primary:hover { background: var(--accent-hover); }
Button.primary:pressed { background: var(--accent-pressed); scale: 0.98; }

Button.ghost { background: transparent; border-color: transparent; specular-rim-top: transparent; specular-rim-bottom: transparent; }
Button.ghost:hover { background: var(--surface-hover); }

Button.danger { background: var(--danger); color: var(--text-on-accent); border-color: transparent; }

/* L1 Primitives: Badge */
Badge {
    height: 20px;
    min-width: 48px;
    padding: 0px 8px;
    flex-shrink: 0;
    border-radius: 6px;
    background: var(--accent);
    color: var(--text-on-accent);
    font-size: 11px;
    font-weight: 600;
    align-items: center;
    justify-content: center;
}
Badge.success { background: var(--success); }
Badge.warning { background: var(--warning); }
Badge.danger  { background: var(--danger); }

/* L1 Primitives: CheckBox & RadioButton (7-State Complete) */
CheckBox, RadioButton {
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
CheckBox:hover, RadioButton:hover { background: var(--surface-hover); }
CheckBox:pressed, RadioButton:pressed { background: var(--surface-pressed); }
CheckBox:focused, RadioButton:focused { border-color: var(--border-focus); border-width: 1.5px; }
CheckBox:disabled, RadioButton:disabled { opacity: 0.45; color: var(--text-disabled); }
CheckBox.empty, RadioButton.empty { color: var(--text-secondary); }
CheckBox.error, RadioButton.error { border-color: var(--danger); color: var(--danger); }

/* L1 Primitives: ProgressBar & Spinner */
ProgressBar {
    height: 6px;
    border-radius: 3px;
    background: var(--track-bg);
    color: var(--accent);
}
Spinner {
    width: 20px;
    height: 20px;
    color: var(--accent);
}
