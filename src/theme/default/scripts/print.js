(() => {
    const button = document.querySelector('[data-print-article]');
    const article = document.querySelector('.article-body');
    if (!button || !article || typeof window.print !== 'function') return;
    const status = document.querySelector('[data-print-status]');
    const label = button.querySelector('span');

    function waitForContent() {
        for (const image of article.querySelectorAll('img')) image.loading = 'eager';
        return new Promise(resolve => {
            const observer = new MutationObserver(check);
            const timer = setTimeout(() => finish(false), 12000);
            function finish(ready) {
                clearTimeout(timer);
                observer.disconnect();
                article.removeEventListener('load', check, true);
                article.removeEventListener('error', check, true);
                document.fonts.removeEventListener('loadingdone', check);
                resolve(ready);
            }
            function check() {
                const rendering = article.querySelector('.math[data-rendered="pending"], .mermaid-diagram[data-rendered="pending"]');
                const imagesReady = [...article.querySelectorAll('img')].every(image => image.complete);
                if (!rendering && imagesReady && document.fonts.status === 'loaded') finish(true);
            }
            observer.observe(article, { subtree: true, childList: true, attributes: true, attributeFilter: ['data-rendered'] });
            article.addEventListener('load', check, true);
            article.addEventListener('error', check, true);
            document.fonts.addEventListener('loadingdone', check);
            check();
        });
    }

    const displayFormulas = () => article.querySelectorAll('div.math > .katex-display');

    addEventListener('beforeprint', () => {
        for (const image of article.querySelectorAll('img')) image.loading = 'eager';
        for (const formula of displayFormulas()) {
            // beforeprint can still see the screen layout. Measure the natural width in em;
            // the print stylesheet will fit it to the actual page column.
            const minWidth = formula.style.minWidth;
            formula.style.minWidth = '0';
            const widthEm = formula.getBoundingClientRect().width / parseFloat(getComputedStyle(formula).fontSize);
            formula.style.minWidth = minWidth;
            if (widthEm > 0) formula.style.setProperty('--print-formula-width-em', widthEm);
        }
    });
    addEventListener('afterprint', () => {
        for (const formula of displayFormulas()) formula.style.removeProperty('--print-formula-width-em');
    });

    button.hidden = false;
    button.addEventListener('click', async () => {
        if (button.getAttribute('aria-disabled') === 'true') return;
        button.setAttribute('aria-disabled', 'true');
        label.textContent = '准备打印…';
        status.hidden = true;
        try {
            if (await waitForContent()) {
                window.print();
            } else {
                status.textContent = '部分图片或图表仍在加载，请稍后再试。';
                status.hidden = false;
            }
        } finally {
            button.removeAttribute('aria-disabled');
            label.textContent = '打印文章';
        }
    });
})();
