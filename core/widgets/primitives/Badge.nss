/* Badge Semantic Stylesheet */
Badge {
    height: 20px;
    padding: 0px 8px;
    border-radius: 10px;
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
Badge:disabled { opacity: 0.45; }
