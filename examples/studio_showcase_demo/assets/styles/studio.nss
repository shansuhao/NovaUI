:root {
    --card-bg: rgba(28, 30, 38, 0.90);
    --card-border: rgba(255, 255, 255, 0.14);
    --rim-top: rgba(255, 255, 255, 0.24);
    --rim-bottom: rgba(0, 0, 0, 0.35);
    --surface-sub: rgba(255, 255, 255, 0.05);
    --surface-border: rgba(255, 255, 255, 0.09);
    --fg-primary: #F5F5F7;
    --fg-secondary: rgba(235, 238, 245, 0.62);
    --fg-muted: rgba(235, 238, 245, 0.44);
    --accent: #0A84FF;
    --badge-bg: rgba(255, 255, 255, 0.10);
    --divider: rgba(255, 255, 255, 0.08);
    --input-bg: rgba(0, 0, 0, 0.28);
    --input-focus: rgba(10, 132, 255, 0.65);
}

:root[theme="light"] {
    --card-bg: rgba(248, 249, 252, 0.92);
    --card-border: rgba(0, 0, 0, 0.10);
    --rim-top: rgba(255, 255, 255, 0.90);
    --rim-bottom: rgba(0, 0, 0, 0.06);
    --surface-sub: rgba(0, 0, 0, 0.035);
    --surface-border: rgba(0, 0, 0, 0.08);
    --fg-primary: #1D1D1F;
    --fg-secondary: rgba(29, 29, 31, 0.64);
    --fg-muted: rgba(29, 29, 31, 0.45);
    --accent: #007AFF;
    --badge-bg: rgba(0, 0, 0, 0.07);
    --divider: rgba(0, 0, 0, 0.08);
    --input-bg: rgba(255, 255, 255, 0.85);
    --input-focus: rgba(0, 122, 255, 0.65);
}

.canvas-gutter {
    padding: 24px;
}

.studio-card {
    width: 392px;
    padding: 16px;
    gap: 12px;
    background: var(--card-bg);
    border-width: 1px;
    border-color: var(--card-border);
    specular-rim-top: var(--rim-top);
    specular-rim-bottom: var(--rim-bottom);
    border-radius: 16px;
    shadow-ambient: 0px 18px 34px rgba(0, 0, 0, 0.42);
    shadow-contact: 0px 2px 6px rgba(0, 0, 0, 0.25);
}

.header-row {
    align-items: center;
    justify-content: space-between;
}

.title-text {
    color: var(--fg-primary);
    font-size: 16px;
    font-weight: semibold;
}

.version-pill {
    padding: 3px 8px;
    border-radius: 99px;
    background: var(--accent);
}

.version-pill-text {
    color: #FFFFFF;
    font-size: 11px;
    font-weight: semibold;
}

.subtitle-text {
    color: var(--fg-secondary);
    font-size: 12px;
}

.section-card {
    padding: 12px;
    gap: 10px;
    border-radius: 12px;
    background: var(--surface-sub);
    border-width: 1px;
    border-color: var(--surface-border);
}

.section-label {
    color: var(--fg-muted);
    font-size: 11px;
    font-weight: semibold;
}

.control-row {
    align-items: center;
    justify-content: space-between;
    gap: 10px;
}

.control-name {
    color: var(--fg-primary);
    font-size: 13px;
}

.control-val {
    color: var(--fg-secondary);
    font-size: 12px;
    width: 44px;
    text-align: right;
}

.toggle-ctrl {
    width: 42px;
    height: 22px;
    flex-shrink: 0;
}

.slider-ctrl {
    flex-grow: 1;
    height: 22px;
}

.search-input {
    height: 32px;
    padding: 6px 10px;
    border-radius: 8px;
    background: var(--input-bg);
    border-width: 1px;
    border-color: var(--surface-border);
    color: var(--fg-primary);
    font-size: 13px;
}

.search-input:focused {
    border-color: var(--input-focus);
}

.vlist-box {
    height: 168px;
    border-radius: 10px;
    background: var(--surface-sub);
    border-width: 1px;
    border-color: var(--surface-border);
    padding: 4px;
}

.vlist-row {
    height: 32px;
    padding: 0px 10px;
    gap: 8px;
    border-radius: 7px;
    align-items: center;
    justify-content: space-between;
    flex-shrink: 0;
    transition: background 110ms ease-out;
}

.vlist-row:hover {
    background: var(--accent);
}

.vlist-row.selected {
    background: var(--accent);
}

.row-title {
    color: var(--fg-primary);
    font-size: 12.5px;
    flex-grow: 1;
}

.row-badge {
    padding: 2px 7px;
    border-radius: 5px;
    background: var(--badge-bg);
    flex-shrink: 0;
}

.row-badge-text {
    color: var(--fg-secondary);
    font-size: 10.5px;
    flex-shrink: 0;
}

/* Parent -> Child & Descendant Cascade Selectors (ZERO manual C++ on-accent!) */
.vlist-row:hover > .row-title {
    color: #FFFFFF;
}

.vlist-row.selected > .row-title {
    color: #FFFFFF;
}

.vlist-row:hover > .row-badge {
    background: rgba(255, 255, 255, 0.22);
}

.vlist-row.selected > .row-badge {
    background: rgba(255, 255, 255, 0.22);
}

.vlist-row:hover .row-badge-text {
    color: #FFFFFF;
}

.vlist-row.selected .row-badge-text {
    color: #FFFFFF;
}

.drop-zone {
    padding: 10px 12px;
    border-radius: 10px;
    background: var(--surface-sub);
    border-width: 1px;
    border-color: var(--surface-border);
    align-items: center;
    justify-content: space-between;
}

.drop-text {
    color: var(--fg-secondary);
    font-size: 12px;
}

.divider-line {
    height: 1px;
    background: var(--divider);
}

.footer-row {
    align-items: center;
    justify-content: space-between;
}

.footer-text {
    color: var(--fg-muted);
    font-size: 11px;
}
