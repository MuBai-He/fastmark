#pragma once
#include "core.h"
#include <QFutureWatcher>
#include <QTimer>
#include <QWebEngineView>
#include <functional>
#include <memory>

class Assets;
class QWebEngineProfile;
using Parsed = std::shared_ptr<Rendered>;

class Preview final : public QWebEngineView {
  public:
    Preview(QWebEngineProfile &, std::function<QString()> source, QWidget *parent);
    void setDocument(const QString &path);
    void edited();
    void setActive(bool active);
    void follow(int sourceLine);
    void updateColors();

  private:
    void launch();
    void finish();
    void acknowledge(const Parsed &, quint64 id);
    Assets *assets;
    std::function<QString()> source;
    QFutureWatcher<Parsed> worker;
    QTimer debounce;
    Parsed shown;
    quint64 documentId = 0, shownId = 0, revision = 0, parsingRevision = 0;
    bool active = true, ready = false, queued = false, busy = false;
};

void registerPreviewScheme();
