(() => {
    function httpsUrl(value) {
        try {
            const url = new URL(value);
            return url.protocol === 'https:' && !url.username && !url.password ? url.href : null;
        } catch {
            return null;
        }
    }

    function loadWallpaper(url) {
        return new Promise((resolve, reject) => {
            const image = new Image();
            const timer = setTimeout(() => {
                image.onload = image.onerror = null;
                image.src = '';
                reject(new Error('Wallpaper timed out'));
            }, 8000);
            image.onload = () => { clearTimeout(timer); resolve(image); };
            image.onerror = () => { clearTimeout(timer); reject(new Error('Wallpaper unavailable')); };
            image.src = url;
        });
    }

    async function initializeBackground() {
        const hero = document.querySelector('.hero');
        if (!hero) return;

        const fallback = hero.querySelector('.hero-background');
        if (fallback) {
            const markLoaded = () => { if (fallback.naturalWidth) hero.classList.add('has-background'); };
            fallback.addEventListener('load', markLoaded, { once: true });
            fallback.addEventListener('error', () => { fallback.remove(); }, { once: true });
            // A cached response can finish before this deferred script attaches its listeners.
            if (fallback.complete && !fallback.naturalWidth) fallback.remove();
            else markLoaded();
        }
        if (hero.dataset.backgroundMode !== 'bing') return;

        try {
            const response = await fetch('https://bing-wallpaper.vuejs.press/api/wallpaper', {
                signal: AbortSignal.timeout(5000), credentials: 'omit', referrerPolicy: 'no-referrer'
            });
            if (!response.ok) return;
            const data = await response.json();
            if (!Array.isArray(data)) return;
            const wallpapers = data.filter(item => item && httpsUrl(item.url));
            if (!wallpapers.length) return;
            const selected = wallpapers[Math.floor(Math.random() * wallpapers.length)];
            const image = await loadWallpaper(httpsUrl(selected.url));
            image.className = 'hero-background';
            image.alt = '';
            fallback?.remove();
            hero.prepend(image);
            hero.classList.add('has-background');

            const credit = hero.querySelector('.hero-credit');
            const language = document.documentElement.lang.toLowerCase().split('-')[0];
            const locale = selected.locales?.[language] || selected.locales?.en;
            const description = [locale?.title, locale?.copyright].filter(value => typeof value === 'string').join(' · ');
            if (description) {
                const source = httpsUrl(locale?.backstage);
                if (source) {
                    const link = document.createElement('a');
                    link.href = source;
                    link.textContent = description;
                    credit.append(link);
                } else {
                    credit.textContent = description;
                }
                credit.hidden = false;
            }
        } catch {
            // Keep the configured image or dynamic gradient background when the remote provider fails.
        }
    }
    initializeBackground();

    const root = document.documentElement;
    const header = document.querySelector('.site-header');
    const pinnedHeader = header && !root.classList.contains('header-static');
    if (pinnedHeader) {
        new ResizeObserver(([entry]) => {
            root.style.setProperty('--header-size', entry.borderBoxSize[0].blockSize + 'px');
        }).observe(header, { box: 'border-box' });
    }

    // Three-State Color Mode Toggle: system (follow OS) <-> light <-> dark
    const toggle = document.querySelector('[data-theme-toggle]');
    const themeIcon = toggle?.querySelector('[data-theme-icon]');
    // The head already reconciled stored preferences with this site's defaults.
    let preference = root.dataset.theme || 'system';
    const systemTheme = matchMedia('(prefers-color-scheme: dark)');

    const applyColorMode = () => {
        if (preference === 'light' || preference === 'dark') {
            root.dataset.theme = preference;
        } else {
            delete root.dataset.theme;
        }
        if (!toggle) return;
        const effectiveDark = preference === 'dark' || (preference === 'system' && systemTheme.matches);
        const labels = {
            system: '跟随系统（当前' + (effectiveDark ? '深色' : '浅色') + '）',
            light: '浅色模式',
            dark: '深色模式'
        };
        const nextMode = getNextMode();
        const nextNames = { system: '跟随系统', light: '浅色模式', dark: '深色模式' };
        const tip = '当前：' + labels[preference] + '，点击切换至' + nextNames[nextMode];
        toggle.setAttribute('aria-label', tip);
        toggle.title = tip;
        if (themeIcon) {
            if (preference === 'system') {
                themeIcon.innerHTML = '<rect width="20" height="14" x="2" y="3" rx="2"/><line x1="8" x2="16" y1="21" y2="21"/><line x1="12" x2="12" y1="17" y2="21"/>';
            } else if (preference === 'light') {
                themeIcon.innerHTML = '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/>';
            } else {
                themeIcon.innerHTML = '<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>';
            }
        }
    };
    const getNextMode = () => {
        if (preference === 'system') return systemTheme.matches ? 'light' : 'dark';
        if (preference === 'dark') return systemTheme.matches ? 'system' : 'light';
        return systemTheme.matches ? 'dark' : 'system';
    };
    if (toggle) {
        applyColorMode();
        toggle.hidden = false;
        systemTheme.addEventListener('change', () => {
            if (preference !== 'system') return;
            applyColorMode();
        });
        toggle.addEventListener('click', () => {
            preference = getNextMode();
            try {
                // Explicit "system" must also override a site's light or dark default.
                localStorage.setItem('razorfolio-color-mode', preference);
            } catch { }
            applyColorMode();
        });
    }

    // MD3 Dynamic Color Seed Popover
    const seedPicker = document.querySelector('[data-seed-picker]');
    const seedTrigger = seedPicker?.querySelector('[data-seed-trigger]');
    const seedMenu = seedPicker?.querySelector('[data-seed-menu]');
    const seedOptions = [...(seedMenu?.querySelectorAll('[data-seed-option]') || [])];
    if (seedPicker && seedTrigger && seedMenu && seedOptions.length) {
        const syncSeedOptions = seed => {
            for (const option of seedOptions) {
                option.setAttribute('aria-checked', String(option.dataset.seedOption === seed));
            }
        };
        const openMenu = option => {
            seedMenu.hidden = false;
            seedTrigger.setAttribute('aria-expanded', 'true');
            option.focus();
        };
        const closeMenu = (restoreFocus = false) => {
            seedMenu.hidden = true;
            seedTrigger.setAttribute('aria-expanded', 'false');
            if (restoreFocus) seedTrigger.focus({ preventScroll: true });
        };

        syncSeedOptions(root.dataset.seed);
        seedPicker.hidden = false;

        seedTrigger.addEventListener('click', () => {
            if (!seedMenu.hidden) return closeMenu();
            openMenu(seedOptions.find(item => item.dataset.seedOption === root.dataset.seed) || seedOptions[0]);
        });
        seedTrigger.addEventListener('keydown', event => {
            if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
            event.preventDefault();
            openMenu(event.key === 'ArrowDown' ? seedOptions[0] : seedOptions.at(-1));
        });
        seedMenu.addEventListener('keydown', event => {
            const index = seedOptions.indexOf(document.activeElement);
            const count = seedOptions.length;
            let next;
            switch (event.key) {
                case 'ArrowDown': next = (index + 1) % count; break;
                case 'ArrowUp': next = (index + count - 1) % count; break;
                case 'Home': next = 0; break;
                case 'End': next = count - 1; break;
                case 'Escape':
                    event.preventDefault();
                    closeMenu(true);
                    return;
                case 'Tab':
                    closeMenu(true);
                    return;
                default: return;
            }
            event.preventDefault();
            seedOptions[next].focus();
        });
        for (const option of seedOptions) {
            option.addEventListener('click', () => {
                const seed = option.dataset.seedOption;
                root.dataset.seed = seed;
                syncSeedOptions(seed);
                try { localStorage.setItem('razorfolio-color-seed', seed); } catch { }
                closeMenu(true);
            });
        }
        const closeIfOutside = event => {
            if (!seedMenu.hidden && !seedPicker.contains(event.target)) closeMenu();
        };
        document.addEventListener('click', closeIfOutside);
        document.addEventListener('focusin', closeIfOutside);
    }

    // Reading Progress Bar & Back-to-Top FAB
    const progressBar = document.querySelector('[data-reading-progress]');
    const backToTop = document.querySelector('[data-back-to-top]');
    if (backToTop) {
        backToTop.hidden = false;
        backToTop.addEventListener('click', event => {
            // Keyboard and assistive activation should resume navigation at the top.
            if (event.detail === 0) document.querySelector('.skip')?.focus({ preventScroll: true });
            // Follow the same CSS motion setting as native anchor navigation.
            window.scrollTo({ top: 0, behavior: 'auto' });
        });
    }
    let scrollChromeScheduled = false;
    function updateScrollChrome() {
        scrollChromeScheduled = false;
        if (progressBar) {
            const maxScroll = document.documentElement.scrollHeight - window.innerHeight;
            const pct = maxScroll > 0 ? Math.min(100, Math.max(0, (window.scrollY / maxScroll) * 100)) : 0;
            progressBar.style.width = pct + '%';
        }
        if (backToTop) {
            const visible = window.scrollY > 320;
            backToTop.classList.toggle('is-visible', visible);
            backToTop.toggleAttribute('inert', !visible);
        }
    }
    function scheduleScrollChrome() {
        if (scrollChromeScheduled) return;
        scrollChromeScheduled = true;
        requestAnimationFrame(updateScrollChrome);
    }
    if (progressBar || backToTop) {
        addEventListener('scroll', scheduleScrollChrome, { passive: true });
        addEventListener('resize', scheduleScrollChrome);
        // Images and disclosure panels can change the scroll range without a scroll or window resize.
        new ResizeObserver(scheduleScrollChrome).observe(document.body);
        updateScrollChrome();
    }

    function revealSidebarArticle(container) {
        const current = container?.querySelector('.sidebar-starred a[aria-current="page"], .sidebar-category a[aria-current="page"]');
        if (!current || !container.clientHeight) return;
        const bounds = container.getBoundingClientRect();
        const item = current.getBoundingClientRect();
        if (item.top < bounds.top || item.bottom > bounds.bottom) {
            container.scrollTop += item.top - bounds.top - container.clientHeight / 2 + item.height / 2;
        }
    }

    const desktopSidebar = document.querySelector('.site-sidebar');
    requestAnimationFrame(() => revealSidebarArticle(desktopSidebar));
    matchMedia('(min-width: 1120px)').addEventListener('change', () => {
        revealSidebarArticle(desktopSidebar);
    });

    const menus = [...document.querySelectorAll('.mobile-navigation, .mobile-sidebar')];
    for (const menu of menus) {
        menu.addEventListener('keydown', event => {
            if (event.key !== 'Escape' || !menu.open) return;
            event.preventDefault();
            menu.open = false;
            menu.querySelector('summary').focus({ preventScroll: true });
        });
        menu.addEventListener('toggle', () => {
            if (!menu.open) return;
            if (menu.matches('.mobile-sidebar')) revealSidebarArticle(menu.querySelector('nav'));
            for (const other of document.querySelectorAll('.mobile-navigation, .mobile-sidebar, .mobile-toc')) {
                if (other !== menu) other.open = false;
            }
        });
        menu.addEventListener('click', event => {
            if (event.target.closest('a')) menu.open = false;
        });
    }
    function closeOutsideMenus(event) {
        for (const menu of menus) {
            if (menu.open && !menu.contains(event.target)) menu.open = false;
        }
    }
    document.addEventListener('click', closeOutsideMenus);
    document.addEventListener('focusin', closeOutsideMenus);

    // Only overflowing content needs an extra keyboard stop.
    const scrollRegions = [...document.querySelectorAll('.article-body pre, .article-body table')];
    const managedRegions = scrollRegions.filter(region => !region.hasAttribute('tabindex'));
    const regionObserver = new ResizeObserver(() => {
        for (const region of managedRegions) {
            if (region.scrollWidth > region.clientWidth + 1) {
                region.tabIndex = 0;
            } else {
                region.removeAttribute('tabindex');
            }
        }
    });
    for (const region of managedRegions) regionObserver.observe(region);

    const articleBody = document.querySelector('.article-body');
    const tocLinks = [...document.querySelectorAll('[data-toc] a')];
    if (!articleBody || !tocLinks.length) return;

    const grid = document.querySelector('.article-grid');
    const mobileToc = document.querySelector('.mobile-toc');
    const currentLabel = mobileToc?.querySelector('.toc-current');
    const desktopToc = document.querySelector('.page-toc nav');
    const linksByHeading = new Map();
    for (const link of tocLinks) {
        const id = decodeURIComponent(link.hash.slice(1));
        if (!linksByHeading.has(id)) linksByHeading.set(id, []);
        linksByHeading.get(id).push(link);
    }

    // Raw author HTML can include additional headings with IDs outside the generated TOC.
    const headings = [...articleBody.querySelectorAll(':is(h2, h3, h4, h5, h6)[id]')]
        .filter(heading => linksByHeading.has(heading.id));
    if (!headings.length) return;

    let scheduled = false;
    let currentHeading;
    function revealCurrentLink(container) {
        if (!container || !container.clientHeight) return;
        const link = container.querySelector('[aria-current="location"]');
        if (!link) return;

        const bounds = container.getBoundingClientRect();
        const item = link.getBoundingClientRect();
        if (item.top < bounds.top + 12) {
            container.scrollTop -= bounds.top + 12 - item.top;
        } else if (item.bottom > bounds.bottom - 12) {
            container.scrollTop += item.bottom - bounds.bottom + 12;
        }
    }

    function updateCurrentHeading() {
        scheduled = false;
        // Native fragment scrolling and the current section must use the same threshold.
        const offset = parseFloat(getComputedStyle(headings[0]).scrollMarginTop);

        let current = headings.findLast(heading => heading.getBoundingClientRect().top <= offset + 2) || headings[0];
        // A short final section may never reach the top of the viewport.
        const bodyBounds = articleBody.getBoundingClientRect();
        if (bodyBounds.top < offset && bodyBounds.bottom <= innerHeight - 24) current = headings.at(-1);
        if (current === currentHeading) return;
        currentHeading = current;

        for (const link of tocLinks) link.removeAttribute('aria-current');
        const currentLinks = linksByHeading.get(current.id) || [];
        for (const link of currentLinks) link.setAttribute('aria-current', 'location');
        if (currentLabel) currentLabel.textContent = currentLinks[0]?.textContent || '';
        // Leave the directory under the reader's control while they interact with it.
        if (!desktopToc?.matches(':hover, :focus-within')) revealCurrentLink(desktopToc);
    }

    function scheduleHeadingUpdate() {
        if (scheduled) return;
        scheduled = true;
        requestAnimationFrame(updateCurrentHeading);
    }

    addEventListener('scroll', scheduleHeadingUpdate, { passive: true });
    addEventListener('resize', scheduleHeadingUpdate);
    const readingObserver = new ResizeObserver(entries => {
        for (const entry of entries) {
            if (entry.target === mobileToc) {
                grid.style.setProperty('--toc-height', entry.borderBoxSize[0].blockSize + 'px');
            }
        }
        scheduleHeadingUpdate();
    });
    if (header) readingObserver.observe(header);
    readingObserver.observe(articleBody);
    if (mobileToc) readingObserver.observe(mobileToc, { box: 'border-box' });
    updateCurrentHeading();

    mobileToc?.addEventListener('toggle', () => {
        if (mobileToc.open) revealCurrentLink(mobileToc.querySelector('nav'));
    });
    mobileToc?.addEventListener('keydown', event => {
        if (event.key !== 'Escape' || !mobileToc.open) return;
        event.preventDefault();
        mobileToc.open = false;
        mobileToc.querySelector('summary').focus({ preventScroll: true });
    });
    document.addEventListener('click', event => {
        if (mobileToc?.open && !mobileToc.contains(event.target)) mobileToc.open = false;
    });

    for (const link of tocLinks) {
        link.addEventListener('click', event => {
            if (event.button !== 0 || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
            const target = document.getElementById(decodeURIComponent(link.hash.slice(1)));
            if (!target) return;
            if (mobileToc) mobileToc.open = false;
            // Keep native fragment history; focus follows keyboard navigation on both layouts.
            requestAnimationFrame(() => {
                updateCurrentHeading();
                if (!target.hasAttribute('tabindex')) target.tabIndex = -1;
                target.focus({ preventScroll: true });
                target.scrollIntoView({ behavior: 'auto', block: 'start' });
            });
        });
    }
})();
