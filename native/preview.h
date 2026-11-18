#pragma once
#include "core.h"
#include <QFutureWatcher>
#include <QTimer>
#include <QWebEngineView>
#include <functional>
#include <memory>
#include <optional>

class Assets;
class QWebEngineProfile;
using Parsed = std::shared_ptr<Rendered>;

class Preview final : public QWebEngineView {
    Q_OBJECT
  public:
    Preview(QWebEngineProfile &, std::function<QString()> source, QWidget *parent);
    void setDocument(const QString &path);
    void edited();
    void setColumn(int left, int right);
    void setActive(bool active);
    void follow(double sourceLine);
    void setScrollSync(bool enabled);
    void readScroll(bool force = false);
    void updateColors();

  signals:
    void scrolledToLine(double line);

  private:
    void launch();
    void applyColumn();
    int leftInset = 0, rightInset = 0;
    void finish();
    void acknowledge(const Parsed &, quint64 id);
    Assets *assets;
    std::function<QString()> source;
    QFutureWatcher<Parsed> worker;
    QTimer debounce;
    Parsed shown;
    std::optional<double> pendingLine;
    std::optional<bool> pendingRead;
    quint64 scrollRequest = 0, shownRevision = 0;
    bool scrollSync = true;
    quint64 documentId = 0, shownId = 0, revision = 0, parsingRevision = 0;
    bool active = true, ready = false, queued = false, busy = false;
};

void registerPreviewScheme();
