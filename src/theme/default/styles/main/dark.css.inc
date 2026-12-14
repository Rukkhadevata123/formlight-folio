    color-scheme: dark;
    --md-surface: oklch(0.155 0.015 var(--seed-h));
    --md-surface-lowest: oklch(0.185 0.018 var(--seed-h));
    --md-surface-low: oklch(0.195 0.019 var(--seed-h));
    --md-surface-container: oklch(0.225 0.021 var(--seed-h));
    --md-surface-high: oklch(0.265 0.024 var(--seed-h));

    --md-primary: oklch(0.79 0.115 var(--seed-h));
    --md-on-primary: oklch(0.22 0.07 var(--seed-h));
    --md-primary-container: oklch(0.32 0.085 var(--seed-h));
    --md-on-primary-container: oklch(0.92 0.045 var(--seed-h));

    --md-secondary-container: oklch(0.28 0.036 var(--seed-h));
    --md-on-secondary-container: oklch(0.89 0.03 var(--seed-h));

    --md-tertiary: oklch(0.80 0.11 var(--tert-h));
    --md-tertiary-container: oklch(0.32 0.075 var(--tert-h));
    --md-on-tertiary-container: oklch(0.93 0.04 var(--tert-h));

    --md-on-surface: oklch(0.92 0.012 var(--seed-h));
    --md-on-surface-variant: oklch(0.73 0.020 var(--seed-h));
    --md-outline: oklch(0.56 0.020 var(--seed-h));
    --md-outline-variant: oklch(0.30 0.022 var(--seed-h));

    /* Dark surfaces absorb shadows. Keep their outlines distinct from interior dividers. */
    --surface-edge: color-mix(in oklab, var(--md-outline-variant), var(--md-outline) 32%);
    --control-surface: var(--md-surface-high);
    --control-highlight: rgb(255 255 255 / 4%);

    --elev-1: 0 2px 10px rgba(0, 0, 0, 0.28);
    --elev-2: 0 8px 28px rgba(0, 0, 0, 0.42);
    --elev-3: 0 14px 44px rgba(0, 0, 0, 0.56);

    --code-background: oklch(0.135 0.016 var(--seed-h));
    --code-toolbar: oklch(0.175 0.018 var(--seed-h));
    --code-border: oklch(0.36 0.022 var(--seed-h));
