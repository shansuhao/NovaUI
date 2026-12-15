/* ProgressBar Semantic Stylesheet */
ProgressBar {
    height: 6px;
    border-radius: 3px;
    background: var(--track-bg);
    color: var(--accent);
}
ProgressBar:disabled { opacity: 0.45; }
ProgressBar.error { color: var(--danger); }
ProgressBar.success { color: var(--success); }
