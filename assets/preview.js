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
    clearScrollAnchor();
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

// Both panes use the top visible Markdown block and progress through that block.
let sourceAnchor = null;
let appliedY = null;
function clearScrollAnchor() {
    document.documentElement.style.overflowAnchor = "";
    sourceAnchor = null;
    appliedY = null;
}
function followBlock(index, fraction) {
    const block = article.children[index];
    let y = 0;
    if (!block) y = document.documentElement.scrollHeight;
    else if (index || fraction) {
        const rect = block.getBoundingClientRect();
        y = scrollY + rect.top + rect.height * fraction;
    }
    document.documentElement.style.overflowAnchor = "none";
    window.scrollTo(0, y);
    sourceAnchor = [index, fraction];
    appliedY = scrollY; // The browser clamps and rounds the requested position.
}

function scrollAnchor(force) {
    if (!force && atAppliedPosition()) return null;
    clearScrollAnchor();
    const blocks = article.children;
    if (!blocks.length || scrollY <= 0) return [-1, 0];
    if (scrollY + innerHeight >= document.documentElement.scrollHeight - 1) return [blocks.length, 0];
    let lo = 0, hi = blocks.length - 1;
    while (lo < hi) {
        const mid = Math.floor((lo + hi) / 2);
        if (blocks[mid].getBoundingClientRect().bottom <= 0) lo = mid + 1;
        else hi = mid;
    }
    const rect = blocks[lo].getBoundingClientRect();
    return [lo, Math.max(0, Math.min(1, -rect.top / Math.max(1, rect.height)))];
}

function atAppliedPosition() {
    if (appliedY === null) return false;
    const limit = Math.max(0, document.documentElement.scrollHeight - innerHeight);
    return Math.abs(scrollY - Math.min(appliedY, limit)) < 1;
}

// Lazy formula layout and image loads can change a target's height after a jump.
new ResizeObserver(() => {
    if (sourceAnchor && atAppliedPosition()) followBlock(...sourceAnchor);
}).observe(article);
