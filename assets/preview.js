"use strict";
const article = document.getElementById("document");
let mathLibrary;
function loadMath() {
    if (!mathLibrary) {
        const style = document.createElement("link");
        style.rel = "stylesheet";
        style.href = "/katex/katex.min.css";
        document.head.append(style);
        mathLibrary = new Promise((resolve, reject) => {
            const script = document.createElement("script");
            script.src = "/katex/katex.min.js";
            script.onload = resolve;
            script.onerror = () => reject(new Error("无法载入 KaTeX"));
            document.head.append(script);
        });
    }
    return mathLibrary;
}
const nearbyMath = new IntersectionObserver(entries => {
    for (const entry of entries) {
        if (!entry.isIntersecting) continue;
        const node = entry.target;
        nearbyMath.unobserve(node);
        loadMath().then(() => {
            if (!node.isConnected) return;
            katex.render(node.textContent, node, {
                displayMode: node.classList.contains("math-display"),
                throwOnError: false, trust: false, output: "htmlAndMathml"
            });
            node.classList.remove("math-pending");
        }).catch(error => { node.title = String(error); });
    }
}, {rootMargin: "500px"});

window.patchDocument = function(start, remove, blocks, documentId, reset) {
    // Remember the first surviving visible block when edits above it change height.
    const anchor = document.elementFromPoint(article.getBoundingClientRect().left + article.clientWidth / 2, 1)?.closest(".block");
    const before = anchor?.getBoundingClientRect().top;
    if (reset) {
        nearbyMath.disconnect();
        article.replaceChildren();
        remove = 0;
        start = 0;
    }
    const next = article.children[start + remove] || null;
    for (let i = 0; i < remove; i++) {
        const old = article.children[start];
        old.querySelectorAll(".math-pending").forEach(node => nearbyMath.unobserve(node));
        old.remove();
    }
    const fragment = document.createDocumentFragment();
    for (const html of blocks) {
        const block = document.createElement("section");
        block.className = "block";
        block.innerHTML = html;
        for (const img of block.querySelectorAll("img")) {
            const src = img.getAttribute("src") || "";
            img.removeAttribute("src");
            if (src && !/^(?:[a-z][a-z0-9+.-]*:|[/\\])/i.test(src)) {
                img.loading = "lazy";
                img.src = "/media/" + documentId + "/" + src;
            }
        }
        for (const node of block.querySelectorAll(".math")) {
            node.classList.add("math-pending");
            nearbyMath.observe(node);
        }
        fragment.append(block);
    }
    article.insertBefore(fragment, next);
    if (reset) window.scrollTo(0, 0);
    else if (anchor?.isConnected) window.scrollBy(0, anchor.getBoundingClientRect().top - before);
};

window.followBlock = function(index, fraction) {
    const block = article.children[index];
    if (!block) return;
    const rect = block.getBoundingClientRect();
    const y = index === 0 && fraction === 0 ? 0 : window.scrollY + rect.top + rect.height * fraction;
    window.scrollTo(0, y);
};
