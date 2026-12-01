#include "block.h"
#include "formula.h"
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QPainter>
#include <QStyle>
#include <QDir>
#include <QFontInfo>
#include <QFileInfo>
#include <QFontDatabase>
#include <QImageReader>
#include <QTextCursor>
#include <QTextTable>
#include <QUrl>
#include <jkqtmathtext/jkqtmathtext.h>
#include <cmath>

namespace {
// Input is an immutable block produced by src/markdown.rs in the same binary.
QString operand(std::span<const uint8_t> &input) {
    size_t length = 0;
    for (unsigned shift = 0;; shift += 7) {
        const uint8_t byte = input.front();
        input = input.subspan(1);
        length |= size_t(byte & 127) << shift;
        if (byte < 128)
            break;
    }
    auto text = QString::fromUtf8(reinterpret_cast<const char *>(input.data()), length);
    input = input.subspan(length);
    return text;
}

struct Scope {
    char tag;
    QTextCharFormat previous;
    quint64 nextItem = 0;
    qsizetype quoteIndex = -1;
};

QImage localImage(const QString &src, const BlockStyle &style) {
    const QUrl url(src);
    if (style.directory.isEmpty() || !url.isRelative() || !url.host().isEmpty() ||
        !QDir::isRelativePath(url.path()))
        return {};
    const QFileInfo file(QDir(style.directory), url.path(QUrl::FullyDecoded));
    const QString path = file.canonicalFilePath();
    const QString prefix = style.directory.endsWith('/') ? style.directory : style.directory + "/";
    static const QStringList types{"png", "jpg", "jpeg", "gif", "webp", "avif", "svg"};
    if (!path.startsWith(prefix) || !types.contains(file.suffix().toLower()))
        return {};
    QImageReader reader(path);
    reader.setAutoTransform(true);
    auto size = reader.size();
    if (size.isValid() && size.width() > style.width * style.pixelRatio)
        reader.setScaledSize(size * (style.width * style.pixelRatio / size.width()));
    return reader.read();
}

constexpr int quoteRuleWidth = 3;
struct QuoteRange {
    QTextBlock first, last;
    int left;
};

class BlockBuilder {
  public:
    BlockBuilder(BlockDocument &doc, const BlockStyle &style)
        : doc(doc), style(style), cursor(&doc), quoteIndent(quoteRuleWidth + QFontInfo(style.font).pixelSize()) {}
    void read(std::span<const uint8_t> bytes) {
        while (!bytes.empty()) {
            char op = char(bytes.front());
            bytes = bytes.subspan(1);
            QString arg;
            if (QByteArrayView("OLITFtkmMf").contains(op))
                arg = operand(bytes);
            if (imageDepth) {
                if (op == '/' && --imageDepth == 0) {
                    auto img = style.textOnly ? QImage{} : localImage(imageSource, style);
                    if (img.isNull())
                        cursor.insertText(alt, format);
                    else
                        image(img, alt);
                } else if (isStart(op)) {
                    ++imageDepth;
                } else if (op == 't' || op == 'k' || op == 'm') {
                    alt += arg;
                }
                continue;
            }
            if (op == 'I') {
                imageDepth = 1;
                imageSource = arg;
                alt.clear();
                beginContent();
            } else if (op == '/') {
                end();
            } else if (isStart(op)) {
                start(op, arg);
            } else {
                leaf(op, arg);
            }
        }
    }

    void positionQuoteRules() {
        // The final block bounds include soft wraps, inline images and formulas.
        auto *layout = doc.documentLayout();
        for (const auto &range : ranges) {
            const auto top = layout->blockBoundingRect(range.first).top();
            const auto bottom = layout->blockBoundingRect(range.last).bottom();
            doc.quoteRules.append(QRectF(range.left, top, quoteRuleWidth, bottom - top));
        }
    }

  private:
    int indent() const { return quotes * quoteIndent + lists * 18; }
    static bool isStart(char tag) { return QByteArrayView("123456pqcOuibesLTIhrdFg").contains(tag); }
    void beginContent() {
        if (needParagraph && !cursor.block().text().isEmpty()) {
            QTextBlockFormat next;
            if (quotes)
                next.setTopMargin(8);
            cursor.insertBlock(next, format);
        }
        needParagraph = false;
        auto bf = cursor.blockFormat();
        const int left = table ? 0 : indent();
        if (bf.leftMargin() != left) {
            bf.setLeftMargin(left);
            cursor.setBlockFormat(bf);
        }
    }
    void start(char op, const QString &arg) {
        stack.append({op, format});
        if (op >= '1' && op <= '6') {
            beginContent();
            static const double scale[]{1.95, 1.55, 1.28, 1.14, 1.05, 1};
            format.setFontPointSize(style.font.pointSizeF() * scale[op - '1']);
            format.setFontWeight(QFont::Bold);
            return;
        }
        switch (op) {
        case 'q': {
            const int ruleLeft = indent();
            ++quotes;
            needParagraph = true;
            beginContent();
            if (!style.textOnly) {
                stack.last().quoteIndex = ranges.size();
                ranges.append({cursor.block(), cursor.block(), ruleLeft});
            }
            format.setForeground(style.palette.placeholderText());
            break;
        }
        case 'u':
        case 'O':
            ++lists;
            stack.last().nextItem = arg.toULongLong();
            break;
        case 'i': {
            needParagraph = true;
            beginContent();
            const bool ordered = stack[stack.size() - 2].tag == 'O';
            auto &list = stack[stack.size() - 2];
            cursor.insertText(ordered ? QString::number(list.nextItem++) + ". " : QStringLiteral("• "), format);
            break;
        }
        case 'p':
            beginContent();
            break;
        case 'c':
            beginContent();
            format.setFontFamilies({QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
            format.setBackground(style.palette.alternateBase());
            break;
        case 'e':
            format.setFontItalic(true);
            break;
        case 'b':
            format.setFontWeight(QFont::Bold);
            break;
        case 's':
            format.setFontStrikeOut(true);
            break;
        case 'L':
            format.setAnchor(true);
            format.setAnchorHref(arg);
            format.setFontUnderline(true);
            format.setForeground(style.palette.link());
            break;
        case 'F':
            beginContent();
            cursor.insertText("[" + arg + "] ", format);
            break;
        case 'T': {
            beginContent();
            columns = arg;
            QTextTableFormat tf;
            tf.setLeftMargin(indent());
            tf.setCellPadding(4);
            tf.setCellSpacing(0);
            tf.setBorder(1);
            tf.setBorderBrush(style.palette.mid());
            tf.setBorderCollapse(true);
            tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
            table = cursor.insertTable(1, qMax(1, int(columns.size())), tf);
            row = -1;
            break;
        }
        case 'h':
        case 'r':
            if (++row)
                table->appendRows(1);
            col = 0;
            if (op == 'h')
                format.setFontWeight(QFont::Bold);
            break;
        case 'd': {
            auto cell = table->cellAt(row, col);
            cursor = cell.firstCursorPosition();
            if (!row) {
                auto cellFormat = cell.format();
                cellFormat.setBackground(style.palette.alternateBase());
                cell.setFormat(cellFormat);
            }
            QTextBlockFormat bf;
            bf.setAlignment(columns.at(col) == 'r'   ? Qt::AlignRight
                            : columns.at(col) == 'c' ? Qt::AlignHCenter
                                                     : Qt::AlignLeft);
            cursor.setBlockFormat(bf);
            ++col;
            break;
        }
        }
    }
    void end() {
        const auto scope = stack.takeLast();
        format = scope.previous;
        switch (scope.tag) {
        case 'T':
            cursor.setPosition(table->lastPosition() + 1);
            table = nullptr;
            break;
        case 'q':
            if (scope.quoteIndex >= 0)
                ranges[scope.quoteIndex].last = cursor.block();
            --quotes;
            needParagraph = true;
            break;
        case 'u':
        case 'O':
            --lists;
            needParagraph = true;
            break;
        case 'p':
        case 'i':
        case 'c':
            needParagraph = true;
            break;
        }
    }
    void image(const QImage &img, const QString &description) {
        const auto key = QStringLiteral("fastmark-image:%1").arg(++imageId);
        doc.addResource(QTextDocument::ImageResource, QUrl(key), img);
        insertImage(key, img.deviceIndependentSize(), description);
    }
    void insertImage(const QString &key, QSizeF size, const QString &description) {
        QTextImageFormat im;
        im.merge(format);
        im.setName(key);
        im.setProperty(QTextFormat::ImageAltText, description);
        im.setVerticalAlignment(QTextCharFormat::AlignMiddle);
        const auto scale = qMin(1.0, qMax(1, style.width - indent()) / size.width());
        im.setWidth(size.width() * scale);
        im.setHeight(size.height() * scale);
        cursor.insertImage(im);
    }
    void checkbox(bool checked, const QString &label) {
        // One themed image per state in this block, shared by every task item.
        const auto key = checked ? QStringLiteral("fastmark-check:on") : QStringLiteral("fastmark-check:off");
        auto &size = checkboxSizes[checked];
        if (size.isEmpty()) {
            auto *theme = QApplication::style();
            size = QSize(theme->pixelMetric(QStyle::PM_IndicatorWidth),
                         theme->pixelMetric(QStyle::PM_IndicatorHeight));
            QImage img(qCeil(size.width() * style.pixelRatio), qCeil(size.height() * style.pixelRatio),
                       QImage::Format_ARGB32_Premultiplied);
            img.setDevicePixelRatio(style.pixelRatio);
            img.fill(Qt::transparent);
            QPainter painter(&img);
            painter.setRenderHint(QPainter::Antialiasing);
            // Work in indicator-relative coordinates so fractional display scales keep smooth edges.
            painter.scale(size.width() / 16., size.height() / 16.);
            painter.setPen(QPen(checked ? style.palette.highlight() : style.palette.placeholderText(), 1.4));
            painter.setBrush(checked ? style.palette.highlight() : style.palette.base());
            painter.drawRoundedRect(QRectF(1, 1, 14, 14), 2.5, 2.5);
            if (checked) {
                painter.setBrush(Qt::NoBrush);
                painter.setPen(
                    QPen(style.palette.highlightedText(), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                const QPointF tick[] = {{4, 8}, {7, 11}, {12, 5}};
                painter.drawPolyline(tick, 3);
            }
            painter.end();
            doc.addResource(QTextDocument::ImageResource, QUrl(key), img);
        }
        insertImage(key, size, label);
    }
    void leaf(char op, QString arg) {
        beginContent();
        auto cf = format;
        switch (op) {
        case 'm':
        case 'M': {
            if (op == 'M') {
                if (!cursor.block().text().isEmpty())
                    cursor.insertBlock();
                auto bf = cursor.blockFormat();
                bf.setAlignment(Qt::AlignCenter);
                cursor.setBlockFormat(bf);
            }
            if (style.textOnly)
                break;
            JKQTMathText math;
            const double points = format.fontPointSize() > 0 ? format.fontPointSize() : style.font.pointSizeF();
            math.setFontPointSize(points * (op == 'M' ? 1.21 : 1.05));
            math.setFontColor(cf.hasProperty(QTextFormat::ForegroundBrush) ? cf.foreground().color()
                                                                           : style.palette.text().color());
            if (parseFormula(math, arg, op == 'M')) {
                const auto img = math.drawIntoImage(false, Qt::transparent, 2, style.pixelRatio);
                if (!img.isNull()) {
                    image(img, arg);
                    if (op == 'M')
                        needParagraph = true;
                    return;
                }
            }
            cf.setToolTip(math.getErrorList().join('\n'));
            break;
        }
        case 'k':
            cf.setFontFamilies({QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
            cf.setBackground(style.palette.alternateBase());
            break;
        case 'f':
            cf.setAnchor(true);
            cf.setAnchorHref("fastmark-note:" + arg);
            cf.setForeground(style.palette.link());
            cf.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
            arg = "[" + arg + "]";
            break;
        case 'n':
            arg = QChar::LineSeparator;
            break;
        case ' ':
            arg = " ";
            break;
        case '+':
        case '_':
            arg = op == '+' ? QStringLiteral("☑") : QStringLiteral("☐");
            if (!style.textOnly) {
                checkbox(op == '+', arg);
                arg.clear();
            }
            arg += ' ';
            break;
        case '-': {
            auto bf = cursor.blockFormat();
            bf.setProperty(QTextFormat::BlockTrailingHorizontalRulerWidth,
                           QTextLength(QTextLength::PercentageLength, 100));
            cursor.setBlockFormat(bf);
            return;
        }
        }
        if (op == 't') {
            if (stack.size() && stack.back().tag == 'c' && arg.endsWith('\n'))
                arg.chop(1);
            arg.replace('\n', QChar::LineSeparator);
        }
        cursor.insertText(arg, cf);
    }

    BlockDocument &doc;
    const BlockStyle &style;
    QTextCursor cursor;
    QTextCharFormat format;
    const int quoteIndent;
    QList<Scope> stack;
    QList<QuoteRange> ranges;
    QSize checkboxSizes[2];
    QTextTable *table = nullptr;
    QString columns, imageSource, alt;
    int row = 0, col = 0, lists = 0, quotes = 0, imageId = 0, imageDepth = 0;
    bool needParagraph = false;
};
} // namespace

std::unique_ptr<BlockDocument> layoutBlock(std::span<const uint8_t> bytes, const BlockStyle &style) {
    auto doc = std::make_unique<BlockDocument>();
    doc->setUndoRedoEnabled(false);
    doc->setDocumentMargin(0);
    doc->setDefaultFont(style.font);
    doc->setLayoutEnabled(false);
    BlockBuilder builder(*doc, style);
    builder.read(bytes);
    doc->setTextWidth(style.width);
    doc->setLayoutEnabled(true);
    builder.positionQuoteRules();
    return doc;
}
