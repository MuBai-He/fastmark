// This archive member is referenced only by Rust's GUI integration test.
#include "editor.h"
#include "preview.h"
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QDragEnterEvent>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QMessageBox>
#include <QMimeData>
#include <QScreen>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QThread>
#include <QWebEngineProfile>
#include <QWindow>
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
    std::fprintf(stderr, "Timed out waiting for %s\n", qPrintable(expr));
    throw std::runtime_error("preview condition timed out");
}
static void checkPreviewReactivation() {
    QWebEngineProfile profile;
    QString markdown = "# Original";
    int snapshots = 0;
    Preview view(profile, [&] {
        ++snapshots;
        return markdown;
    }, nullptr);
    view.show();
    until(&view, "document.querySelector('h1')?.textContent === 'Original'");
    const int initial = snapshots;
    view.setActive(false);
    view.setActive(true);
    tick(100);
    require(snapshots == initial, "unchanged preview was parsed again");

    view.setActive(false);
    markdown = "# Updated";
    view.edited();
    view.setActive(true);
    view.setActive(false);
    view.setActive(true);
    until(&view, "document.querySelector('h1')?.textContent === 'Updated'");
    tick(100);
    require(snapshots == initial + 1, "hidden edit did not reuse the in-flight parse");
}
static void writeFile(const QString &path, const QByteArray &bytes) {
    QFile f(path);
    require(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size(), "write fixture");
}
static bool dropFiles(QWidget *target, const QList<QUrl> &urls) {
    auto *window = target->window();
    const QPoint point = target->mapTo(window, target->rect().center());
    QMimeData mime;
    mime.setUrls(urls);
    const auto actions = Qt::CopyAction | Qt::MoveAction;
    QDragEnterEvent enter(point, actions, &mime, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(window->windowHandle(), &enter);
    if (!enter.isAccepted())
        return false;
    QDragMoveEvent move(point, actions, &mime, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(window->windowHandle(), &move);
    if (!move.isAccepted())
        return false;
    QDropEvent drop(point, actions, &mime, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(window->windowHandle(), &drop);
    return drop.isAccepted() && drop.dropAction() == Qt::CopyAction;
}
extern "C" int fastmark_kde_test(bool software, const char *longExample) {
    prepareQt(software);
    char name[] = "fastmark-test";
    int argc = 1;
    char *argv[] = {name, nullptr};
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QWebEngineProfile profile;
    Editor window(profile);
    window.show();
    tick(10);
    try {
        checkPreviewReactivation();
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
        require(!window.source->document()->isModified(), "empty window started with unsaved changes");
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
                evaluate(view, "!!document.elementFromPoint(article.getBoundingClientRect().left+article.clientWidth/2,innerHeight/2)?.closest('.block')")
                    .toBool(),
                "blank viewport");
        }
        require(evaluate(view, "scrollY").toInt() > 2000, "manual scroll");
        const auto shots = qEnvironmentVariable("FASTMARK_TEST_SNAPSHOTS");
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
        require(window.source->firstLine() > 50, "preview scroll did not move the editor");
        const auto selection = window.source->textCursor();
        evaluate(view, "window.scrollTo(0, document.documentElement.scrollHeight)");
        tick(250);
        require(bar->value() == bar->maximum(), "preview end did not reach source end");
        require(window.source->textCursor() == selection, "scrolling moved the insertion point");
        evaluate(view, "window.scrollTo(0,0)");
        tick(200);
        require(bar->value() == bar->minimum(), "preview top did not reach source top");
        auto *sync = window.findChild<QAction *>("syncScroll");
        sync->setChecked(false);
        evaluate(view, "window.scrollBy(0,900)");
        tick(100);
        require(bar->value() == bar->minimum(), "disabled sync moved the editor");
        sync->setChecked(true);
        until(view, "scrollY === 0");
        bar->setValue(int(bar->maximum() * 0.6));
        until(view, "scrollY > document.documentElement.scrollHeight * 0.4");
        window.findChild<QAction *>("mode0")->trigger();
        const int fullWidth = window.centralWidget()->width();
        require(window.source->width() == fullWidth && !view->isVisible(), "editor-only mode");
        cursor.insertText(" hidden edit\u00a0✓");
        window.findChild<QAction *>("mode1")->trigger();
        until(view, "document.querySelector('main').textContent.includes('hidden edit')");
        require(view->isVisible() && view->width() < fullWidth && window.source->width() < fullWidth, "split panes");
        until(view, QString("innerWidth === %1").arg(view->width()));
        require(window.save(), "save file");
        QFile saved(path);
        require(saved.open(QIODevice::ReadOnly), "read saved file");
        require(saved.readAll().endsWith("last edit hidden edit\xc2\xa0✓"), "UTF-8 round trip");
        window.findChild<QAction *>("mode2")->trigger();
        require(!window.source->isVisible() && view->isVisible(), "preview-only mode");
        require(view->width() == fullWidth, "preview did not fill workspace");
        until(view, "document.body.clientWidth === document.documentElement.clientWidth");
        evaluate(view, "scrollTo(0,0)");
        window.setMode(ViewMode::Split);
        tick(200);
        require(bar->value() == bar->minimum(), "return from preview-only lost the reading position");
        const int splitWidth = window.source->width();
        auto *rightPane = window.childAt(view->mapTo(&window, QPoint(view->width() * 3 / 4, view->height() / 2)));
        require(rightPane && (rightPane == view || view->isAncestorOf(rightPane)), "split preview blocked");
        window.setMode(ViewMode::Edit);
        window.setMode(ViewMode::Preview);
        require(view->width() == fullWidth, "split to editor to preview width");
        until(view, QString("innerWidth === %1 && !document.body.style.marginLeft").arg(fullWidth));
        window.setMode(ViewMode::Edit);
        require(window.source->isVisible() && window.source->width() == fullWidth, "preview to editor");
        window.setMode(ViewMode::Preview);
        window.setMode(ViewMode::Split);
        require(window.source->width() == splitWidth, "split width lost");
        window.setMode(ViewMode::Preview);
        require(view->isVisible() && view->width() == fullWidth, "editor to preview width");
        const auto other = dir.filePath("第二份 笔记 #1.md");
        writeFile(other, "# New page");
        const auto url = QUrl::fromLocalFile(other);
        require(!dropFiles(view, {url, QUrl::fromLocalFile(path)}), "multiple documents accepted");
        require(!dropFiles(view, {QUrl::fromLocalFile(dir.path())}), "directory accepted");
        require(dropFiles(view, {url}), "file drop on preview rejected");
        until(view, "document.querySelector('h1')?.textContent === 'New page' && scrollY === 0");
        const auto third = dir.filePath("third.md");
        writeFile(third, "# Third page");
        require(dropFiles(view, {QUrl::fromLocalFile(third)}), "consecutive preview drop rejected");
        until(view, "document.querySelector('h1')?.textContent === 'Third page'");
        window.setMode(ViewMode::Split);
        window.source->insertPlainText("draft ");
        auto example = QUrl::fromLocalFile(QFile::decodeName(longExample));
        require(dropFiles(window.source->viewport(), {example}), "file drop on editor rejected");
        QTimer::singleShot(0, [] {
            if (auto *prompt = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                prompt->done(QMessageBox::Cancel);
        });
        tick(100);
        require(window.source->markdownText() == "draft # Third page" && window.isWindowModified(),
                "cancelled drop replaced the draft");
        require(window.save(), "save draft");
        require(dropFiles(window.source->viewport(), {example}), "long document drop rejected");
        until(view, "document.querySelector('h1')?.textContent === '长文综合测试' && !!document.querySelector('.katex')");
        evaluate(view, "Array.from(document.querySelectorAll('h3')).find(h=>h.textContent.includes('LM-MIDDLE')).scrollIntoView()");
        tick(500);
        const int middle = window.source->document()->find("LM-MIDDLE").blockNumber();
        require(middle > 30000 && qAbs(window.source->firstLine() - middle) < 4, "middle checkpoint mismatch");
        // A single logical source line covers multiple screens in this paragraph.
        evaluate(view, "window.tall = Array.from(document.querySelectorAll('p')).find(p=>p.textContent.startsWith('采样 001')).parentElement;"
                       "tall.scrollIntoView()");
        until(view, "tall.querySelector('.katex') !== null");
        evaluate(view, "scrollBy(0,tall.getBoundingClientRect().top + tall.offsetHeight * 0.45)");
        tick(250);
        const int tallLine = window.source->document()->find("采样 001 的归一化权重").blockNumber();
        require(qAbs(window.source->firstLine() - (tallLine + 0.45)) < 0.08, "lost soft-wrap position");
        bar->setValue(bar->value() + 5);
        tick(200);
        const double previewFraction = evaluate(view, "-tall.getBoundingClientRect().top / tall.offsetHeight").toDouble();
        require(qAbs(previewFraction - (window.source->firstLine() - tallLine)) < 0.02, "wrapped line did not follow back");
        auto endCursor = window.source->textCursor();
        endCursor.movePosition(QTextCursor::End);
        window.source->setTextCursor(endCursor);
        const int sourceEnd = bar->value();
        until(view, "scrollY + innerHeight >= document.documentElement.scrollHeight - 2");
        tick(300);
        require(evaluate(view, "scrollY + innerHeight >= document.documentElement.scrollHeight - 2").toBool(),
                "lost bottom alignment after math layout");
        require(bar->value() == sourceEnd, "feedback displaced the source");
        return 0;
    } catch (const std::exception &err) {
        std::fprintf(stderr, "%s\n", err.what());
        return 1;
    }
}
