(function() {
    document._title_start = "Алексей Морозов ‣ ";

    const scriptEl = document.currentScript || document.querySelector('script[src*="common.js"]');
    document._root_path = scriptEl ? new URL('.', scriptEl.src).href : '/';

    const params = new URLSearchParams(window.location.search);
    const args = {};
    for (const [key, value] of params.entries()) {
        if (key in args) {
            if (!Array.isArray(args[key]))
                args[key] = [args[key]];
            args[key].push(value);
        } else {
            args[key] = value;
        }
    }

    window._args = args;
    window._en = args.language === "english";

    window.MakeLanguageSwitchUrl = function() {
        const url = new URL(window.location.href);
        if (window._en)
            url.searchParams.delete("language");
        else
            url.searchParams.set("language", "english");
        return url.toString();
    };
})();

function ShowEmail() {
    const email = window.atob("YWxla3NleS5mLm1vcm96b3ZAeWFuZGV4LnJ1");
    if (navigator.clipboard) {
        navigator.clipboard.writeText(email);
        alert("Скопировано в буфер обмена\n\n" + email);
    } else {
        alert(email);
    }
}

function StartPage(title) {
    document.title = document._title_start + title;
    
    const a = document.createElement('div');
    a.id = "main";
    const b = document.createElement('div');
    const c = document.createElement('div');
    c.className = 'h1';

    const d = document.createElement('div');
    
    const homeLink = document.createElement('a');
    homeLink.href = document._root_path + 'index.html';
    homeLink.textContent = 'Алексей Морозов';

    d.append(homeLink, ' ‣ ', title);
    c.append(d);

    b.appendChild(c);
    a.appendChild(b);
    document.body.appendChild(a);    
    document._main = b;
    
    document.addEventListener('DOMContentLoaded', () => {
        while (a.nextSibling) {
            const node = a.nextSibling;
            if (node.tagName === 'SCRIPT' || node.tagName === 'STYLE')
                a.parentNode.insertBefore(node, a);
            else
                b.appendChild(node);
        }
    });

    const socials = [
        { name: 'YouTube', url: 'https://www.youtube.com/@Alemorf' },
        { name: 'Rutube', url: 'https://rutube.ru/channel/23923803' },
        { name: 'VK Video', url: 'https://vkvideo.ru/@alemorfhobby' },
        { name: 'GitHub', url: 'https://github.com' },
        { name: 'Email', url: 'javascript:ShowEmail()' },
    ];

    const socialsWrap = document.createElement('div');
    socialsWrap.className = 'social';

    for (const item of socials) {
        const s = document.createElement('a');
        s.href = item.url;
        s.textContent = "↗" + item.name;
        if (!item.url.startsWith('javascript:'))
            s.target = '_blank';
        socialsWrap.appendChild(s);
    }
    c.appendChild(socialsWrap);
}
