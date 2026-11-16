// This archive member is referenced only by Rust's GUI integration test.
#include "editor.h"
#include "preview.h"
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QScreen>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QThread>
#include <QWebEngineProfile>
#include <cstdio>
#include <stdexcept>

void prepareQt(bool);
static void require(bool ok, const char *detail) {
    if (!ok)
        throw std::runtime_error(detail);
}
static void tick(int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}
static QVariant evaluate(Preview *view, const QString &code) {
    struct Call {
        bool done = false;
        QVariant result;
    };
    auto call = std::make_shared<Call>();
    view->page()->runJavaScript(code, [call](const QVariant &v) {
        call->done = true;
        call->result = v;
    });
    QElapsedTimer timer;
    timer.start();
    while (!call->done && timer.elapsed() < 5000)
        tick(2);
    require(call->done, "JavaScript timed out");
    return call->result;
}
static void until(Preview *v, const QString &expr) {
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 10000) {
        if (evaluate(v, expr).toBool())
            return;
        tick(10);
    }
    qWarning() << "Timed out:" << expr << evaluate(v, "document.body?.innerText?.slice(0,200)");
    throw std::runtime_error("preview condition timed out");
}
static void writeFile(const QString &path, const QByteArray &bytes) {
    QFile f(path);
    require(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size(), "write fixture");
}
extern "C" int leaf_kde_test(bool software) {
    prepareQt(software);
    char name[] = "leafmark-test";
    int argc = 1;
    char *argv[] = {name, nullptr};
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QWebEngineProfile profile;
    Editor window(profile);
    window.show();
    tick(10);
    try {
        QTemporaryDir dir;
        require(dir.isValid(), "temporary directory");
        const auto path = dir.filePath("notes.md");
        QByteArray text =
            "# Field notes\n\n$x^2$\n\n- [x] item\n\n|a|b|\n|-|-|\n|1|2|\n\n![icon](sample.svg)\n\n";
        for (int i = 0; i < 1000; ++i)
            text += QString("第 %1 段，积分 $\\int_0^{%1} x^2\\,dx$。\n\n").arg(i).toUtf8();
        writeFile(path, text);
        writeFile(
            dir.filePath("sample.svg"),
            R"(<svg xmlns="http://www.w3.org/2000/svg" width="12" height="12"><circle cx="6" cy="6" r="5"/></svg>)");
        QElapsedTimer timer;
        timer.start();
        window.openPath(path);
        auto *view = window.preview;
        until(view, "!!document.querySelector('.katex') && !!document.querySelector('table') && "
                    "document.querySelector('img')?.naturalWidth === 12");
        require(evaluate(view, "document.querySelectorAll('.math').length").toInt() == 1001, "formula count");
        const int first = evaluate(view, "document.querySelectorAll('.katex').length").toInt();
        require(first > 0 && first < 1001, "viewport formula rendering");
        std::fprintf(stderr, "Open to visible math: %lld ms; equations: %d/1001\n",
                     static_cast<long long>(timer.elapsed()), first);
        until(view, "document.fonts.check('16px KaTeX_Main')");
        evaluate(view, "window.firstBlock=document.querySelector('.block');window.firstMath=document."
                       "querySelector('.katex');true");
        auto cursor = window.source->textCursor();
        cursor.movePosition(QTextCursor::End);
        timer.restart();
        cursor.insertText("\nlast edit");
        until(view, "document.querySelector('main')?.lastElementChild?.textContent.includes('last edit')");
        std::fprintf(stderr, "Edit to updated DOM: %lld ms\n", static_cast<long long>(timer.elapsed()));
        require(evaluate(view, "firstBlock===document.querySelector('.block') && "
                               "firstMath===document.querySelector('.katex')")
                    .toBool(),
                "unchanged nodes replaced");
        for (int i = 0; i < 30; ++i) {
            evaluate(view, "window.scrollBy(0,97)");
            tick(17);
            require(
                evaluate(view, "!!document.elementFromPoint(innerWidth/2,innerHeight/2)?.closest('.block')")
                    .toBool(),
                "blank viewport");
        }
        require(evaluate(view, "scrollY").toInt() > 2000, "manual scroll");
        const auto shots = qEnvironmentVariable("LEAFMARK_TEST_SNAPSHOTS");
        if (!shots.isEmpty()) {
            QDir().mkpath(shots);
            for (int i = 0; i < 3; ++i) {
                evaluate(view, "window.scrollBy(0,53)");
                tick(80);
                auto pix = view->screen()->grabWindow(window.winId(), view->mapTo(&window, QPoint()).x(),
                                                      view->mapTo(&window, QPoint()).y(), view->width(),
                                                      view->height());
                require(pix.save(shots + QString("/scroll-%1.png").arg(i)), "save scroll capture");
            }
        }
        auto bar = window.source->verticalScrollBar();
        bar->setValue(int(bar->maximum() * 0.6));
        until(view, "scrollY > document.documentElement.scrollHeight * 0.4");
        window.findChild<QAction *>("mode0")->trigger();
        require(!view->isVisible(), "editor-only mode");
        cursor.insertText(" hidden edit\u00a0✓");
        window.findChild<QAction *>("mode1")->trigger();
        until(view, "document.querySelector('main').textContent.includes('hidden edit')");
        require(window.save(), "save file");
        QFile saved(path);
        require(saved.open(QIODevice::ReadOnly), "read saved file");
        require(saved.readAll().endsWith("last edit hidden edit\xc2\xa0✓"), "UTF-8 round trip");
        window.findChild<QAction *>("mode2")->trigger();
        require(!window.source->isVisible() && view->isVisible(), "preview-only mode");
        const auto other = dir.filePath("other.md");
        writeFile(other, "# New page");
        window.openPath(other);
        until(view, "document.querySelector('h1')?.textContent === 'New page' && scrollY === 0");
        return 0;
    } catch (const std::exception &err) {
        qWarning() << err.what();
        return 1;
    }
}
