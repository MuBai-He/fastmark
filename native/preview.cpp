#include "preview.h"
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineUrlScheme>
#include <QWebEngineUrlSchemeHandler>
#include <QtConcurrentRun>

static const QUrl home(QStringLiteral("fastmark://app/index.html"));

void registerPreviewScheme() {
    QWebEngineUrlScheme scheme("fastmark");
    scheme.setSyntax(QWebEngineUrlScheme::Syntax::Host);
    scheme.setFlags(QWebEngineUrlScheme::SecureScheme | QWebEngineUrlScheme::CorsEnabled);
    QWebEngineUrlScheme::registerScheme(scheme);
}

class Assets final : public QWebEngineUrlSchemeHandler {
  public:
    using QWebEngineUrlSchemeHandler::QWebEngineUrlSchemeHandler;
    QString directory;
    quint64 id = 0;
    void requestStarted(QWebEngineUrlRequestJob *job) override {
        const auto url = job->requestUrl();
        const auto path = url.path(QUrl::FullyDecoded);
        if (url.host() != "app" || job->requestMethod() != "GET") {
            job->fail(QWebEngineUrlRequestJob::RequestDenied);
            return;
        }
        const static QHash<QString, QByteArray> images{
            {"png", "image/png"},   {"jpg", "image/jpeg"}, {"jpeg", "image/jpeg"}, {"svg", "image/svg+xml"},
            {"webp", "image/webp"}, {"gif", "image/gif"},  {"avif", "image/avif"}};
        const static QHash<QString, QByteArray> resources{
            {"html", "text/html"}, {"css", "text/css"}, {"js", "text/javascript"}, {"woff2", "font/woff2"}};
        QString file;
        QByteArray type;
        if (path.startsWith("/media/")) {
            const QString prefix = "/media/" + QString::number(id) + "/";
            if (!directory.isEmpty() && path.startsWith(prefix)) {
                file = QFileInfo(QDir(directory), path.mid(prefix.size())).canonicalFilePath();
                if (file.startsWith(directory.endsWith('/') ? directory : directory + "/")) {
                    type = images.value(QFileInfo(file).suffix().toLower());
                }
            }
        } else {
            file = ":/fastmark" + path;
            type = resources.value(QFileInfo(file).suffix());
        }
        auto stream = new QFile(file, job);
        if (type.isEmpty() || !stream->open(QIODevice::ReadOnly)) {
            job->fail(QWebEngineUrlRequestJob::UrlNotFound);
            return;
        }
        job->reply(type, stream);
    }
};

class Page final : public QWebEnginePage {
  public:
    using QWebEnginePage::QWebEnginePage;

  protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool mainFrame) override {
        if (mainFrame && url.adjusted(QUrl::RemoveFragment) == home)
            return true;
        const auto scheme = url.scheme();
        if (mainFrame && type == NavigationTypeLinkClicked &&
            (scheme == "https" || scheme == "http" || scheme == "mailto"))
            QDesktopServices::openUrl(url);
        return false;
    }
};

Preview::Preview(QWebEngineProfile &profile, std::function<QString()> getSource, QWidget *parent)
    : QWebEngineView(parent), assets(new Assets(&profile)), source(std::move(getSource)) {
    profile.installUrlSchemeHandler("fastmark", assets);
    setPage(new Page(&profile, this));
    settings()->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, false);
    settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, false);
    settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, false);
    settings()->setAttribute(QWebEngineSettings::WebGLEnabled, false);
    settings()->setAttribute(QWebEngineSettings::PdfViewerEnabled, false);
    setContextMenuPolicy(Qt::NoContextMenu);
    debounce.setSingleShot(true);
    debounce.setInterval(28);
    connect(&debounce, &QTimer::timeout, this, &Preview::launch);
    connect(&worker, &QFutureWatcher<Parsed>::finished, this, &Preview::finish);
    connect(this, &QWebEngineView::loadFinished, this, [this](bool ok) {
        ready = ok;
        if (ok) {
            shown.reset();
            updateColors();
            applyColumn();
            launch();
        }
    });
    connect(page(), &QWebEnginePage::scrollPositionChanged, this, [this] { readScroll(); });
    load(home);
}

void Preview::updateColors() {
    const auto palette = QApplication::palette();
    page()->setBackgroundColor(palette.base().color());
    if (!ready)
        return;
    const auto color = [&](QPalette::ColorRole role) { return palette.color(role).name(); };
    const QString js =
        QStringLiteral("Object.assign(document.documentElement.style,{colorScheme:'%1'});"
                       "for(const [k,v] of "
                       "Object.entries({paper:'%2',ink:'%3',muted:'%4',line:'%5',accent:'%6',code:'%7'}))"
                       "document.documentElement.style.setProperty('--'+k,v)")
            .arg(palette.base().color().lightness() < 128 ? "dark" : "light", color(QPalette::Base),
                 color(QPalette::Text), color(QPalette::PlaceholderText), color(QPalette::Mid),
                 color(QPalette::Link), color(QPalette::AlternateBase));
    page()->runJavaScript(js);
}

void Preview::setColumn(int left, int right) {
    if (leftInset == left && rightInset == right)
        return;
    leftInset = left;
    rightInset = right;
    if (ready)
        applyColumn();
}

void Preview::applyColumn() {
    page()->runJavaScript(QString("Object.assign(document.body.style,{marginLeft:'%1px',marginRight:'%2px'})")
                              .arg(leftInset / zoomFactor()).arg(rightInset / zoomFactor()));
}

void Preview::setDocument(const QString &path) {
    pendingLine.reset();
    pendingRead.reset();
    assets->id = ++documentId;
    assets->directory = path.isEmpty() ? QString() : QFileInfo(path).canonicalPath();
    edited();
}

void Preview::edited() {
    ++revision;
    if (active)
        debounce.start();
}

void Preview::setActive(bool enabled) {
    if (active == enabled)
        return;
    active = enabled;
    if (active)
        launch();
    else
        debounce.stop();
}

void Preview::launch() {
    if (!active || !ready || busy || debounce.isActive() || (shown && shownRevision == revision))
        return;
    busy = true;
    parsingRevision = revision;
    // Snapshot the widget on its own thread. Only UTF-8 conversion and parsing run in the worker.
    worker.setFuture(QtConcurrent::run([text = source()] {
        const auto bytes = text.toUtf8();
        return Parsed(fastmark_render(bytes.constData(), bytes.size()), fastmark_render_free);
    }));
}

void Preview::finish() {
    if (parsingRevision != revision || !active) {
        busy = false;
        launch();
        return;
    }
    const auto next = worker.result();
    const auto id = documentId;
    char *patch = fastmark_patch(shown.get(), next.get(), id, !shown || shownId != id);
    if (!patch) {
        acknowledge(next, id);
        return;
    }
    const auto script = QString::fromUtf8(patch);
    fastmark_string_free(patch);
    page()->runJavaScript(script, [self = QPointer<Preview>(this), next, id](const QVariant &value) {
        if (!self)
            return; // Qt may complete callbacks after the widget is destroyed.
        if (value.toBool())
            self->acknowledge(next, id);
        else {
            self->busy = false;
            self->shown.reset();
            if (self->parsingRevision != self->revision)
                self->launch();
        }
    });
}

void Preview::acknowledge(const Parsed &next, quint64 id) {
    shown = next;
    shownId = id;
    shownRevision = parsingRevision;
    busy = false;
    if (shownRevision == revision) {
        if (pendingLine)
            follow(*pendingLine);
        else if (pendingRead)
            readScroll(*pendingRead);
    }
    launch();
}

void Preview::setScrollSync(bool enabled) {
    scrollSync = enabled;
    ++scrollRequest;
    pendingLine.reset();
    pendingRead.reset();
    if (!enabled && ready)
        page()->runJavaScript("clearScrollAnchor()");
}

void Preview::follow(double sourceLine) {
    if (!scrollSync)
        return;
    ++scrollRequest;
    pendingRead.reset();
    if (!shown || shownId != documentId || shownRevision != revision || busy) {
        pendingLine = sourceLine;
        return;
    }
    pendingLine.reset();
    double fraction;
    auto index = fastmark_block_at(shown.get(), sourceLine, &fraction);
    page()->runJavaScript(QString("followBlock(%1,%2)").arg(index).arg(fraction, 0, 'g', 12));
}

void Preview::readScroll(bool force) {
    if (!scrollSync)
        return;
    if (!shown || shownId != documentId || shownRevision != revision || busy) {
        pendingRead = force || pendingRead.value_or(false);
        return;
    }
    pendingRead.reset();
    const auto request = scrollRequest;
    page()->runJavaScript(force ? "scrollAnchor(true)" : "scrollAnchor(false)",
                          [self = QPointer<Preview>(this), request, rev = revision](const QVariant &value) {
        if (!self || self->scrollRequest != request || self->revision != rev)
            return;
        const auto anchor = value.toList();
        if (anchor.size() == 2) {
            const int index = anchor[0].toInt();
            emit self->scrolledToLine(index < 0 ? 0 : fastmark_line_at(self->shown.get(), index, anchor[1].toDouble()));
        }
    });
}
