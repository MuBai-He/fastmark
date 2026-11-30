#pragma once
#include <QTextDocument>
#include <QPalette>
#include <memory>
#include <span>
#include <cstdint>

struct BlockStyle {
    QFont font;
    QPalette palette;
    QString directory;
    int width;
    qreal pixelRatio;
    bool textOnly = false;
};

class BlockDocument final : public QTextDocument {
  public:
    QList<QRectF> quoteRules;
};

std::unique_ptr<BlockDocument> layoutBlock(std::span<const uint8_t> bytes, const BlockStyle &style);
