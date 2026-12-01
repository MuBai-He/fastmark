#include "formula.h"
#include <QHash>
#include <QStringList>
#include <jkqtmathtext/jkqtmathtext.h>

namespace {
qsizetype commandEnd(const QString &s, qsizetype start) {
    qsizetype end = start + 1;
    while (end < s.size() && s[end].unicode() < 128 && s[end].isLetter())
        ++end;
    return end == start + 1 ? qMin(end + 1, s.size()) : end;
}

// JKQTMathText's matrix environments default to left-aligned columns. Its
// array environment accepts an explicit alignment for each column.
QString centeredMatrices(const QString &tex) {
    if (!tex.contains("matrix}"))
        return tex;
    static const QHash<QString, QPair<QString, QString>> delimiters{{"matrix", {"", ""}},
                                                                    {"pmatrix", {"\\left(", "\\right)"}},
                                                                    {"bmatrix", {"\\left[", "\\right]"}},
                                                                    {"Bmatrix", {"\\left\\{", "\\right\\}"}},
                                                                    {"vmatrix", {"\\left|", "\\right|"}},
                                                                    {"Vmatrix", {"\\left\\|", "\\right\\|"}}};
    struct Environment {
        QString name;
        qsizetype header;
        int groupDepth;
        int column = 1, width = 1;
    };
    QList<Environment> stack;
    QStringList parts;
    qsizetype copied = 0;
    int groupDepth = 0;
    for (qsizetype i = 0; i < tex.size();) {
        const auto start = i++;
        if (tex[start] == '{')
            ++groupDepth;
        if (tex[start] == '}')
            --groupDepth;
        const bool atCell = !stack.isEmpty() && stack.last().groupDepth == groupDepth;
        if (tex[start] == '&' && atCell) {
            auto &env = stack.last();
            ++env.column;
            env.width = qMax(env.width, env.column);
        }
        if (tex[start] != '\\')
            continue;
        i = commandEnd(tex, start);
        const auto cmd = QStringView(tex).sliced(start + 1, i - start - 1);
        if (cmd == u"\\" && atCell)
            stack.last().column = 1;
        if (cmd == u"verb" && i < tex.size()) {
            if (tex[i] == '*' && i + 1 < tex.size())
                ++i;
            const auto end = tex.indexOf(tex[i], i + 1);
            if (end < 0)
                return tex;
            i = end + 1;
        }
        if ((cmd != u"begin" && cmd != u"end") || i >= tex.size() || tex[i] != '{')
            continue;
        const auto end = tex.indexOf('}', i + 1);
        if (end < 0)
            return tex;
        const QString name = tex.mid(i + 1, end - i - 1);
        i = end + 1;
        if (cmd == u"begin" && (name == "verbatim" || name == "verbatim*" || name == "lstlisting")) {
            const QString close = "\\end{" + name + "}";
            const auto stop = tex.indexOf(close, i);
            if (stop < 0)
                return tex;
            i = stop + close.size();
            continue;
        }
        const auto delimiter = delimiters.constFind(name);
        if (cmd == u"begin") {
            stack.append({name, -1, groupDepth});
            if (delimiter == delimiters.cend())
                continue;
            parts << tex.mid(copied, start - copied);
            stack.last().header = parts.size();
            parts << delimiter->first + "\\begin{array}{";
        } else {
            if (stack.isEmpty() || stack.last().name != name)
                return tex;
            const auto env = stack.takeLast();
            if (env.header < 0)
                continue;
            parts[env.header] += QString(env.width, 'c') + "}";
            parts << tex.mid(copied, start - copied) << "\\end{array}" + delimiter->second;
        }
        copied = i;
    }
    if (parts.isEmpty() || !stack.isEmpty())
        return tex;
    parts << tex.mid(copied);
    return parts.join(QString());
}

// A TeX argument is a balanced group, one control sequence, or one character.
qsizetype argumentEnd(const QString &s, qsizetype start) {
    if (start >= s.size() || s[start] == '}')
        return start;
    if (s[start] == '\\')
        return commandEnd(s, start);
    if (s[start] != '{')
        return start + 1 + (s[start].isHighSurrogate() && start + 1 < s.size() && s[start + 1].isLowSurrogate());
    int depth = 1;
    for (qsizetype i = start + 1; i < s.size(); ++i) {
        if (s[i] == '\\')
            i = commandEnd(s, i) - 1;
        else if (s[i] == '{')
            ++depth;
        else if (s[i] == '}' && !--depth)
            return i + 1;
    }
    return start;
}

// JKQTMathText requires braces for several common TeX commands. Retry only
// rejected formulas, preserving control-sequence boundaries and nested groups.
QString explicitArguments(QString s) {
    for (qsizetype i = 0; i < s.size();) {
        if (s[i] != '\\') {
            ++i;
            continue;
        }
        const qsizetype start = i;
        i = commandEnd(s, i);
        const auto name = s.mid(start + 1, i - start - 1);
        int count = 1;
        if (name == "tfrac" || name == "frac")
            count = 2;
        else if (name != "mathbb" && name != "mathsf" && name != "boldsymbol" && name != "pmod")
            continue;

        if (name == "boldsymbol" || name == "pmod") {
            const QString replacement = name == "pmod" ? "\\;(\\mathrm{mod}\\;" : "\\mathbfit";
            s.replace(start, i - start, replacement);
            i = start + replacement.size();
        }
        qsizetype arg = i;
        for (int n = 0; n < count; ++n) {
            qsizetype token = arg;
            while (token < s.size() && s[token].isSpace())
                ++token;
            s.remove(arg, token - arg);
            const auto end = argumentEnd(s, arg);
            if (arg == end)
                break;
            if (s[arg] != '{') {
                s.insert(end, '}');
                s.insert(arg, '{');
                arg = end + 2;
            } else
                arg = end;
            if (name == "pmod")
                s.insert(arg, ')');
        }
    }
    return s;
}
} // namespace

bool parseFormula(JKQTMathText &math, const QString &source) {
    auto parse = [&](const QString &tex) { return math.parse("$" + tex + "$") && math.getErrorList().isEmpty(); };
    auto tryArguments = [&](const QString &tex) {
        if (parse(tex))
            return true;
        const auto expanded = explicitArguments(tex);
        return expanded != tex && parse(expanded);
    };
    const auto original = source.trimmed();
    const auto centered = centeredMatrices(original);
    return tryArguments(centered) || (centered != original && tryArguments(original));
}
