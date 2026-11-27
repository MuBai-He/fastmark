#include "editor.h"
#include "preview.h"
#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/SyntaxHighlighter>
#include <KSyntaxHighlighting/Theme>
#include <KToolBar>
#include <QActionGroup>
#include <QApplication>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QScrollBar>
#include <QScopedValueRollback>
#include <QSplitter>
#include <QStackedLayout>
#include <QStatusBar>
#include <QTextBlock>
#include <QWebEngineProfile>
#include <algorithm>

double SourceEdit::firstLine() const {
    auto *bar = verticalScrollBar();
    if (bar->value() == bar->minimum())
        return 0;
    // Ctrl+End can expose the last line without consuming the bottom document margin.
    if (bar->value() == bar->maximum() || cursorForPosition(viewport()->rect().bottomRight()).atEnd())
        return document()->blockCount();
    const auto block = firstVisibleBlock();
    return block.blockNumber() + double(bar->value() - block.firstLineNumber()) / qMax(1, block.lineCount());
}

void SourceEdit::scrollToLine(double line) {
    auto *bar = verticalScrollBar();
    if (line >= document()->blockCount()) {
        bar->setValue(bar->maximum());
    } else {
        auto block = document()->findBlockByNumber(int(line));
        if (!block.isValid())
            return;
        blockBoundingRect(block); // Resolve soft wraps before using visual line numbers.
        bar->setValue(block.firstLineNumber() + int((line - block.blockNumber()) * block.lineCount()));
    }
}

QString SourceEdit::markdownText() const {
    // Qt's toPlainText() also changes non-breaking spaces to ordinary spaces.
    return document()->toRawText().replace(QChar::ParagraphSeparator, u'\n');
}

Editor::Editor(QWebEngineProfile &profile) {
    setAcceptDrops(true);
    resize(1100, 730);
    auto *workspace = new QWidget(this);
    auto *layers = new QStackedLayout(workspace);
    layers->setContentsMargins(0, 0, 0, 0);
    layers->setStackingMode(QStackedLayout::StackAll);
    splitter = new QSplitter(workspace);
    source = new SourceEdit(splitter);
    source->setObjectName("source");
    source->setFrameShape(QFrame::NoFrame);
    auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    source->setFont(font);
    source->document()->setDocumentMargin(18);
    source->setTabStopDistance(QFontMetricsF(font).horizontalAdvance(' ') * 4);
    highlight = new KSyntaxHighlighting::SyntaxHighlighter(source->document());
    highlight->setDefinition(syntax.definitionForName("Markdown"));
    preview = new Preview(profile, [this] { return source->markdownText(); }, workspace);
    splitter->addWidget(source);
    previewSpace = new QWidget(splitter);
    splitter->addWidget(previewSpace);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({535, 565});
    layers->addWidget(preview);
    layers->addWidget(splitter);
    layers->setCurrentWidget(splitter);
    setCentralWidget(workspace);
    qApp->installEventFilter(this);
    colors();

    auto fileMenu = menuBar()->addMenu("文件(&F)");
    auto editMenu = menuBar()->addMenu("编辑(&E)");
    auto viewMenu = menuBar()->addMenu("视图(&V)");
    auto toolbar = new KToolBar(this, true, false);
    toolbar->setObjectName("mainToolBar");
    toolbar->setWindowTitle("工具栏");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    addToolBar(toolbar);
    auto add = [this](QMenu *menu, const QString &name, const QString &icon, QKeySequence shortcut, auto fn) {
        auto action = menu->addAction(QIcon::fromTheme(icon), name);
        action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, fn);
        return action;
    };
    add(fileMenu, "新建", "document-new", QKeySequence::New, [this] {
        if (allowReplace()) {
            doc.reset(fastmark_document_new());
            install({}, {});
        }
    });
    toolbar->addAction(add(fileMenu, "打开…", "document-open", QKeySequence::Open, [this] {
        const auto name = QFileDialog::getOpenFileName(
            this, "打开 Markdown 文件", path, "Markdown (*.md *.markdown *.mkd *.mdown);;所有文件 (*)");
        if (!name.isEmpty())
            openPath(name);
    }));
    toolbar->addAction(add(fileMenu, "保存", "document-save", QKeySequence::Save, [this] { save(); }));
    add(fileMenu, "另存为…", "document-save-as", QKeySequence::SaveAs, [this] { save(true); });
    fileMenu->addSeparator();
    add(fileMenu, "关闭", "window-close", QKeySequence::Close, [this] { close(); });
    auto undo = add(editMenu, "撤销", "edit-undo", QKeySequence::Undo, [this] { source->undo(); });
    auto redo = add(editMenu, "重做", "edit-redo", QKeySequence::Redo, [this] { source->redo(); });
    undo->setEnabled(false);
    redo->setEnabled(false);
    connect(source, &QPlainTextEdit::undoAvailable, undo, &QAction::setEnabled);
    connect(source, &QPlainTextEdit::redoAvailable, redo, &QAction::setEnabled);

    toolbar->addSeparator();
    auto group = new QActionGroup(this);
    const QStringList names{"编辑", "双栏", "预览"};
    const QStringList icons{"document-edit", "view-split-left-right", "document-preview"};
    for (int i = 0; i < names.size(); ++i) {
        auto action = add(viewMenu, names[i], icons[i], QKeySequence(QString("Ctrl+%1").arg(i + 1)),
                          [this, i] { setMode(i); });
        action->setObjectName(QString("mode%1").arg(i));
        action->setCheckable(true);
        group->addAction(action);
        action->setChecked(i == 1);
        toolbar->addAction(action);
    }
    viewMenu->addSeparator();
    auto tracking = viewMenu->addAction("双栏同步滚动");
    tracking->setObjectName("syncScroll");
    tracking->setCheckable(true);
    tracking->setChecked(true);
    connect(tracking, &QAction::toggled, this, [this](bool enabled) {
        follow = enabled;
        preview->setScrollSync(follow && currentMode == 1);
        if (follow)
            preview->follow(source->firstLine());
    });
    connect(source->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] {
        if (!applyingScroll)
            preview->follow(source->firstLine());
    });
    connect(preview, &Preview::scrolledToLine, this, [this](double line) {
        QScopedValueRollback guard(applyingScroll, true);
        source->scrollToLine(line);
    });
    position = new QLabel;
    position->setContentsMargins(8, 0, 8, 0);
    statusBar()->addPermanentWidget(position);
    auto cursorChanged = [this] {
        const auto cursor = source->textCursor();
        position->setText(
            QString("行 %1　列 %2").arg(cursor.blockNumber() + 1).arg(cursor.positionInBlock() + 1));
    };
    connect(source, &QPlainTextEdit::cursorPositionChanged, this, cursorChanged);
    connect(source, &QPlainTextEdit::textChanged, preview, &Preview::edited);
    connect(source->document(), &QTextDocument::modificationChanged, this, [this] { title(); });
    cursorChanged();
    source->document()->setModified(false);
    title();
    source->setFocus();
}

void Editor::colors() {
    if (!highlight)
        return;
    highlight->setTheme(syntax.defaultTheme(palette().base().color().lightness() < 128
                                                ? KSyntaxHighlighting::Repository::DarkTheme
                                                : KSyntaxHighlighting::Repository::LightTheme));
    if (preview)
        preview->updateColors();
}
bool Editor::eventFilter(QObject *watched, QEvent *event) {
    if (watched == previewSpace && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
        layoutPanes();
    if (event->type() != QEvent::DragEnter && event->type() != QEvent::DragMove && event->type() != QEvent::Drop)
        return KMainWindow::eventFilter(watched, event);
    // Let Qt route the native drag session, including its target cleanup after each drop.
    auto *target = qobject_cast<QWidget *>(watched);
    if (!target || target->window() != this)
        return KMainWindow::eventFilter(watched, event);

    auto *drop = static_cast<QDropEvent *>(event);
    const auto urls = drop->mimeData()->urls();
    if (std::none_of(urls.cbegin(), urls.cend(), [](const QUrl &url) { return url.isLocalFile(); }))
        return KMainWindow::eventFilter(watched, event);

    drop->ignore();
    if (urls.size() == 1 && drop->possibleActions().testFlag(Qt::CopyAction)) {
        const QString file = urls.front().toLocalFile();
        if (QFileInfo(file).isFile()) {
            drop->setDropAction(Qt::CopyAction);
            drop->accept();
            if (event->type() == QEvent::Drop)
                QTimer::singleShot(0, this, [this, file] { openPath(file); });
        }
    }
    return true;
}

void Editor::changeEvent(QEvent *e) {
    KMainWindow::changeEvent(e);
    if (e->type() == QEvent::PaletteChange)
        colors();
}
void Editor::layoutPanes() {
    // The WebEngine surface stays at window width. Only the editor and handle
    // cover it, so Chromium can reflow directly from one column width to the next.
    if (currentMode == 1) {
        const auto column = previewSpace->geometry();
        splitter->setMask(QRegion(splitter->rect()).subtracted(column));
        preview->setColumn(column.x(), splitter->width() - column.right() - 1);
    } else {
        splitter->clearMask();
        if (currentMode == 2)
            preview->setColumn(0, 0);
    }
}

void Editor::setMode(int mode) {
    if (currentMode == mode)
        return;
    const bool fromPreview = currentMode == 2;
    currentMode = mode;
    preview->setScrollSync(false);
    preview->setActive(mode != 0);
    previewSpace->setVisible(mode != 0);
    splitter->setVisible(mode != 2);
    splitter->refresh();
    layoutPanes();
    preview->setEnabled(mode != 0);
    if (mode == 1 && follow) {
        preview->setScrollSync(true);
        if (fromPreview)
            preview->readScroll(true);
        else
            preview->follow(source->firstLine());
    }
    if (mode == 2)
        preview->setFocus();
    else
        source->setFocus();
}
void Editor::title() {
    setWindowTitle((path.isEmpty() ? QString("未命名") : QFileInfo(path).fileName()) + "[*] — Fastmark");
    setWindowModified(source->document()->isModified());
}
void Editor::install(const QString &name, const QString &text) {
    path = name;
    preview->setDocument(path);
    source->setPlainText(text);
    source->document()->setModified(false);
    title();
}
void Editor::openPath(const QString &name) {
    if (!allowReplace())
        return;
    char *reply = fastmark_open(doc.get(), QFile::encodeName(name).constData());
    const auto result = QJsonDocument::fromJson(QByteArray(reply)).object();
    fastmark_string_free(reply);
    if (result.contains("error")) {
        QMessageBox::warning(this, "无法打开文件", result["error"].toString());
        return;
    }
    install(QFileInfo(name).absoluteFilePath(), result["text"].toString());
}
bool Editor::save(bool choose) {
    QString name = path;
    if (choose || name.isEmpty()) {
        name = QFileDialog::getSaveFileName(this, "保存 Markdown 文件", path.isEmpty() ? "未命名.md" : path,
                                            "Markdown (*.md *.markdown);;所有文件 (*)");
        if (name.isEmpty())
            return false;
    }
    const auto bytes = source->markdownText().toUtf8();
    if (char *error =
            fastmark_save(doc.get(), QFile::encodeName(name).constData(), bytes.constData(), bytes.size())) {
        const auto msg = QString::fromUtf8(error);
        fastmark_string_free(error);
        QMessageBox::warning(this, "保存失败", msg);
        return false;
    }
    if (name != path) {
        path = name;
        preview->setDocument(path);
    }
    source->document()->setModified(false);
    title();
    return true;
}
bool Editor::allowReplace() {
    if (!source->document()->isModified())
        return true;
    auto answer = QMessageBox::warning(this, "保存修改", "保存当前文档的修改？",
                                       QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                                       QMessageBox::Save);
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && save());
}
bool Editor::queryClose() {
    return allowReplace();
}

void initResources() {
    Q_INIT_RESOURCE(assets);
}
void prepareQt(bool software) {
    if (software) {
        qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
                qgetenv("QTWEBENGINE_CHROMIUM_FLAGS") + " --disable-gpu --disable-gpu-compositing");
        qputenv("QT_QUICK_BACKEND", "software");
        QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    }
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    registerPreviewScheme();
    initResources();
    QCoreApplication::setOrganizationName("Fastmark");
    QCoreApplication::setApplicationName("fastmark");
    QGuiApplication::setDesktopFileName("fastmark");
}
extern "C" int fastmark_kde_run(char *program, const char *file, bool software) {
    prepareQt(software);
    int argc = 1;
    char *argv[] = {program, nullptr};
    QApplication app(argc, argv);
    QGuiApplication::setApplicationDisplayName("Fastmark");
    QApplication::setWindowIcon(QIcon::fromTheme("fastmark", QIcon(":/fastmark/fastmark.svg")));
    QWebEngineProfile profile;
    profile.setHttpCacheType(QWebEngineProfile::NoCache);
    // KMainWindow is delete-on-close. Destroy the window before its off-the-record profile.
    QPointer<Editor> window = new Editor(profile);
    window->show();
    if (file)
        window->openPath(QFile::decodeName(file));
    const auto result = app.exec();
    delete window.data();
    return result;
}
