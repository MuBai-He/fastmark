#include "formula.h"
#include <jkqtmathtext/jkqtmathtext.h>

namespace {
qsizetype commandEnd(const QString &s, qsizetype start) {
    qsizetype end = start + 1;
    while (end < s.size() && s[end].unicode() < 128 && s[end].isLetter())
        ++end;
    return end == start + 1 ? qMin(end + 1, s.size()) : end;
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
    const auto tex = source.trimmed();
    if (parse(tex))
        return true;
    const auto explicitTex = explicitArguments(tex);
    return explicitTex != tex && parse(explicitTex);
}
