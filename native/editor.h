#pragma once
#include "core.h"
#include <KMainWindow>
#include <KSyntaxHighlighting/Repository>
#include <QPlainTextEdit>
#include <QPointer>
#include <memory>
class Preview;
class QSplitter;
class QLabel;
class QWebEngineProfile;
namespace KSyntaxHighlighting {
class SyntaxHighlighter;
}

class SourceEdit final : public QPlainTextEdit {
  public:
    using QPlainTextEdit::QPlainTextEdit;
    double firstLine() const;
    void scrollToLine(double line);
    QString markdownText() const;
};

enum class ViewMode { Edit, Split, Preview };

class Editor final : public KMainWindow {
  public:
    explicit Editor(QWebEngineProfile &);
    void openPath(const QString &path);
    bool save(bool choose = false);
    void setMode(ViewMode mode);
    bool queryClose() override;
    SourceEdit *source;
    Preview *preview = nullptr;

  protected:
    void changeEvent(QEvent *) override;
    bool eventFilter(QObject *, QEvent *) override;

  private:
    QSplitter *splitter;
    ViewMode currentMode = ViewMode::Split;
    void install(const QString &name, const QString &text);
    void title();
    void colors();
    bool allowReplace();
    std::unique_ptr<Document, decltype(&fastmark_document_free)> doc{fastmark_document_new(), fastmark_document_free};
    KSyntaxHighlighting::Repository syntax;
    KSyntaxHighlighting::SyntaxHighlighter *highlight = nullptr;
    QLabel *position;
    QString path;
    bool follow = true, applyingScroll = false;
};
