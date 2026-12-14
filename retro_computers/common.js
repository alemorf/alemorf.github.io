'use strict';

(function() {
    document._title_start = "Алексей Морозов ‣ ";
    document._up_path = "";

    const common_js = document.currentScript || document.querySelector('script[src*="common.js"]');
    if (common_js) {
        const rootUrl = new URL('.', common_js.src);
        const rootHref = rootUrl.href;
        document._rootHref = rootHref;
        const currentUrl = new URL(window.location.href);
        currentUrl.search = '';
        currentUrl.hash = '';
        const currentHref = currentUrl.href;

        if (currentHref !== rootHref && currentHref !== rootHref + 'index.html') {
            document._up_path = rootHref + 'index.html';
            if (currentHref.startsWith(rootHref)) {
                const parts = currentHref.slice(rootHref.length).split('/').filter(Boolean);
                if (parts.length >= 2) {
                    document._up_path = rootHref + "computer.html?id=" + encodeURIComponent(parts[0]);
                }
            }
        }
    }

    const params = new URLSearchParams(window.location.search);
    const args = {};
    for (const [key, value] of params.entries()) {
        if (Object.prototype.hasOwnProperty.call(args, key)) {
            if (!Array.isArray(args[key])) {
                args[key] = [args[key]];
            }
            args[key].push(value);
        } else {
            args[key] = value;
        }
    }

    window._args = args;
    window._en = args.language === "english";

    window.MakeLanguageSwitchUrl = function() {
        const url = new URL(window.location.href);
        if (window._en) {
            url.searchParams.delete("language");
        } else {
            url.searchParams.set("language", "english");
        }
        return url.toString();
    };
})();

function StartPage(title) {
    if (document._start_page_called) {
        alert("StartPage() called!");
        return;
    }
    document._start_page_called = true;

    const link = document.createElement('link');
    link.rel = 'stylesheet';
    link.type = 'text/css';
    link.href = document._rootHref + 'style.css';
    document.head.appendChild(link);

    let meta = document.querySelector('meta[name="viewport"]');
    if (!meta) {
        meta = document.createElement('meta');
        meta.name = 'viewport';
        document.head.appendChild(meta);
    }
    meta.content = 'width=device-width, initial-scale=1.0';

    document.title = document._title_start + title;

    const contentContainer = document.createElement('div');
    const header = document.createElement('div');
    header.className = 'h1';

    const titleBlock = document.createElement('div');
    if (document._up_path != "") {
        const homeLink = document.createElement('a');
        homeLink.className = "h1_home";
        homeLink.href = document._up_path;
        homeLink.title = window._en ? "Back" : "Назад";
        homeLink.textContent = "↖";
        titleBlock.append(homeLink);
    }
    titleBlock.append(title);
    header.append(titleBlock);

    function ShowEmail() {
        const email = window.atob("YWxla3NleS5mLm1vcm96b3ZAeWFuZGV4LnJ1");
        if (navigator.clipboard) {
            const successMsg = window._en ? "Copied to clipboard:\n\n" : "Скопировано в буфер обмена:\n\n";
            navigator.clipboard.writeText(email)
                .then(() => alert(successMsg + email))
                .catch(() => alert(email)); // Если браузер заблокировал доступ к буферу
        } else {
            alert(email);
        }
    }

    const socials = [
        { name: 'YouTube', url: 'https://www.youtube.com/@Alemorf' },
        { name: 'Rutube', url: 'https://rutube.ru/channel/23923803' },
        { name: 'VKVideo', url: 'https://vkvideo.ru/@alemorfhobby' },
        { name: 'GitHub', url: 'https://github.com/alemorf' },
        { name: 'Email', onClick: ShowEmail },
    ];

    const socialsWrap = document.createElement('div');
    socialsWrap.className = "h1_right";

    const authorName = document.createElement('div');
    authorName.textContent = window._en ? 'Aleksey Morozov (Alemorf)' : 'Алексей Морозов (Alemorf)';
    socialsWrap.append(authorName);

    const linksContainer = document.createElement('div');
    for (const item of socials) {
        const link = document.createElement('a');
        link.textContent = item.name + "↗";
        if (item.onClick) {
            link.href = '#';
            link.addEventListener('click', (e) => {
                e.preventDefault();
                item.onClick();
            });
        } else {
            link.href = item.url;
            link.target = '_blank';
            link.rel = 'noopener noreferrer';
        }
        linksContainer.appendChild(link);
    }
    socialsWrap.append(linksContainer);
    header.append(socialsWrap);

    contentContainer.appendChild(header);
    document._main = contentContainer;

    const mainWrapper = document.createElement('div');
    mainWrapper.id = "main";
    mainWrapper.appendChild(contentContainer);

    document.body.appendChild(mainWrapper);

    document.addEventListener('DOMContentLoaded', () => {
        let afterMain = false;
        for (const node of Array.from(document.body.childNodes)) {
            if (node === mainWrapper) {
                afterMain = true;
                continue;
            }
            if (!afterMain) continue;
            if (node.nodeType === Node.ELEMENT_NODE &&
               (node.tagName === 'SCRIPT' || node.tagName === 'STYLE' || node.tagName === 'NOSCRIPT'))
                continue;
            contentContainer.appendChild(node);
        }
    });
}
