#include "formuladelimiters.h"
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <utility>
#include <jkqtmathtext/jkqtmathtext.h>
#include <jkqtmathtext/nodes/jkqtmathtextbracenode.h>
#include <jkqtmathtext/nodes/jkqtmathtextinstructionnode.h>
#include <jkqtmathtext/nodes/jkqtmathtextfracnode.h>

namespace {
class MiddleBar final : public JKQTMathTextNode {
public:
    MiddleBar(JKQTMathText &math, bool doubleBar) : JKQTMathTextNode(&math), doubleBar(doubleBar) {}

    JKQTMathTextNodeSize extent;

    double draw(QPainter &painter, double x, double y, JKQTMathTextEnvironment env) const override {
        const auto font = env.getFont(parentMathText);
        const double stroke = JKQTMathTextGetFontLineWidth(font, painter.device());
        const double width = getSize(painter, env).width;
        const double center = x + width / 2;
        const auto line = [&](double cx) {
            painter.fillRect(QRectF(cx - stroke * 0.375, y - extent.baselineHeight, stroke * 0.75, extent.overallHeight),
                             env.color);
        };
        if (doubleBar) {
            line(center - stroke);
            line(center + stroke);
        } else {
            line(center);
        }
        return x + width;
    }

protected:
    JKQTMathTextNodeSize getSizeInternal(QPainter &painter, JKQTMathTextEnvironment env) const override {
        // Reserve width only. The contents on either side determine the height.
        const QFontMetricsF metrics(env.getFont(parentMathText), painter.device());
        return {metrics.horizontalAdvance(u'M') * (doubleBar ? 0.6 : 0.45), 0, 0, metrics.strikeOutPos()};
    }

private:
    bool doubleBar;
};

class MiddleGroup final : public JKQTMathTextSingleChildNode {
public:
    MiddleGroup(JKQTMathText &math, JKQTMathTextBraceNode &brace, QList<MiddleBar *> bars)
        : JKQTMathTextSingleChildNode(brace.getChild(), &math), brace(brace), bars(std::move(bars)) {}

    double draw(QPainter &painter, double x, double y, JKQTMathTextEnvironment env) const override {
        // Use the enclosing delimiters' actual ascent and descent on this paint device.
        const auto extent = brace.getSize(painter, env);
        for (auto *bar : bars)
            bar->extent = extent;
        return getChild()->draw(painter, x, y, env);
    }

protected:
    JKQTMathTextNodeSize getSizeInternal(QPainter &painter, JKQTMathTextEnvironment env) const override {
        return getChild()->getSize(painter, env);
    }

private:
    JKQTMathTextBraceNode &brace;
    QList<MiddleBar *> bars;
};

// JKQTMathText reserves the larger of the body and label widths. When the
// label is wider, keep that space but draw the brace over just the body.
class AnnotatedBrace final : public JKQTMathTextFracNode {
public:
    using JKQTMathTextFracNode::JKQTMathTextFracNode;

    double draw(QPainter &painter, double x, double y, JKQTMathTextEnvironment env) const override {
        auto labelEnv = env;
        labelEnv.fontSize *= parentMathText->getUnderbraceFactor();
        const auto body = getChild1()->getSize(painter, env);
        const auto label = getChild2()->getSize(painter, labelEnv);
        if (label.width <= body.width)
            return JKQTMathTextFracNode::draw(painter, x, y, env);

        const auto box = getSize(painter, env);
        const auto font = env.getFont(parentMathText);
        const double xHeight = JKQTMathTextGetTightBoundingRect(font, "x", painter.device()).height();
        const double gap = xHeight * parentMathText->getUnderbraceSeparationXFactor();
        const double depth = qMin(body.width / 2, xHeight * parentMathText->getUnderbraceBraceSizeXFactor());
        const bool above = getMode() == MTFMoverbrace;
        const double center = x + box.width / 2;
        const double braceY = above ? y - body.baselineHeight - gap - depth / 2
                                    : y + body.getDescent() + gap + depth / 2;
        painter.save();
        painter.translate(center, braceY);
        if (above)
            painter.scale(1, -1);
        painter.fillPath(JKQTMathTextMakeHBracePath(0, 0, body.width, depth,
                                                   JKQTMathTextGetFontLineWidth(font, painter.device())), env.color);
        painter.restore();
        getChild1()->draw(painter, center - body.width / 2, y, env);
        const double labelY = above ? y - box.baselineHeight + label.baselineHeight
                                    : y + box.getDescent() - label.getDescent();
        getChild2()->draw(painter, center - label.width / 2, labelY, labelEnv);
        return x + box.width;
    }
};

// Each left/right group collects only its own middle bars.
JKQTMathTextNode *bind(JKQTMathText &math, JKQTMathTextNode *node, QList<MiddleBar *> *bars) {
    if (auto *instruction = dynamic_cast<JKQTMathTextInstruction1Node *>(node); bars && instruction &&
        instruction->getInstructionName() == "userfont") {
        const auto tag = instruction->getParameters().value(0);
        if (tag == "FastmarkMiddleSingle" || tag == "FastmarkMiddleDouble") {
            auto *bar = new MiddleBar(math, tag == "FastmarkMiddleDouble");
            bars->append(bar);
            return bar;
        }
    }
    if (auto *brace = dynamic_cast<JKQTMathTextBraceNode *>(node)) {
        QList<MiddleBar *> local;
        if (auto *replacement = bind(math, brace->getChild(), &local))
            brace->replaceAndDeleteChild(replacement);
        if (!local.isEmpty())
            brace->replaceChild(new MiddleGroup(math, *brace, std::move(local)));
    } else if (auto *single = dynamic_cast<JKQTMathTextSingleChildNode *>(node)) {
        if (auto *replacement = bind(math, single->getChild(), bars))
            single->replaceAndDeleteChild(replacement);
    } else if (auto *multi = dynamic_cast<JKQTMathTextMultiChildNode *>(node)) {
        const auto children = multi->getChildren();
        for (qsizetype i = 0; i < children.size(); ++i) {
            if (auto *replacement = bind(math, children[i], bars))
                multi->replaceAndDeleteChild(i, replacement);
        }
    }
    if (auto *frac = dynamic_cast<JKQTMathTextFracNode *>(node); frac &&
        (frac->getMode() == JKQTMathTextFracNode::MTFMoverbrace || frac->getMode() == JKQTMathTextFracNode::MTFMunderbrace)) {
        auto *replacement = new AnnotatedBrace(&math, frac->getChild1(), frac->getChild2(), frac->getMode());
        frac->clearChildren(false); // ownership moved to the replacement
        return replacement;
    }
    return nullptr;
}
} // namespace

void layoutFormulaDelimiters(JKQTMathText &math) {
    bind(math, math.getNodeTree(), nullptr);
}
