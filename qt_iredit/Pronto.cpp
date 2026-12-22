/**
 * @file Pronto.cpp
 * @brief Parsed pronto infrared timing data and its display representation.
 */
#include "Pronto.h"
#include "internal/ir_document/functions.h"

namespace iredit {
Pronto Pronto::parse(const QString &text) {
    auto tokens = text.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (tokens.size() < 4 || tokens.size() > 131076)
        fail("Enter a complete Pronto Hex code.");
    Pronto p;
    for (const auto &t : tokens) {
        if (!QRegularExpression("^[0-9a-fA-F]{4}$").match(t).hasMatch())
            fail("Each Pronto word must contain four hexadecimal digits.");
        p.words.append(t.toUShort(nullptr, 16));
    }
    if (p.words[0] != 0)
        fail("Only modulated raw Pronto codes beginning with 0000 are supported.");
    if (!p.words[1])
        fail("Pronto carrier frequency must not be zero.");
    if (tokens.size() != 4 + 2 * (int(p.words[2]) + int(p.words[3])) || p.pairs() < 2)
        fail("Pronto pulse count does not match its header.");
    for (int i = 4; i < p.words.size(); ++i)
        if (!p.words[i])
            fail("Pronto pulse durations must not be zero.");
    return p;
}
} // namespace iredit

namespace iredit {
QString Pronto::text() const {
    QStringList out;
    for (auto w : words)
        out.append(QString("%1").arg(w, 4, 16, QChar('0')).toUpper());
    return out.join(' ');
}
} // namespace iredit

namespace iredit {
double Pronto::frequency() const {
    return 1000000.0 / (words.at(1) * 0.241246);
}
} // namespace iredit

namespace iredit {
int Pronto::pairs() const {
    return words.size() < 4 ? 0 : int(words[2]) + int(words[3]);
}
} // namespace iredit

namespace iredit {
QByteArray Pronto::toRnet() const {
    parse(text());
    if (words[2] && words[3])
        fail("Separate Pronto introduction and repeat sequences cannot be converted to R-net yet.");
    int middle = pairs() - 2;
    if (middle > 255)
        fail("This code has too many pulse pairs for R-net format 2.");
    int divisor = std::lround(words[1] * 0.241246 / 0.25);
    if (divisor < 1 || divisor > 65535)
        fail("Carrier frequency is outside the supported R-net range.");
    QByteArray out;
    out.append(char(2));
    auto appendWord = [&](quint16 v) {
        auto le = qToLittleEndian(v);
        out.append(reinterpret_cast<const char *>(&le), 2);
    };
    appendWord(divisor);
    out.append(char(middle));
    appendWord(words[4]);
    appendWord(words[5]);
    appendWord(words[words.size() - 2]);
    appendWord(words.last());
    for (int i = 6; i < words.size() - 2; ++i) {
        if (words[i] > 255)
            fail("An internal pulse exceeds the R-net format 2 range.");
        out.append(char(words[i]));
    }
    return out;
}
} // namespace iredit

namespace iredit {
QString Pronto::fromRnet(const QByteArray &code) {
    if (code.size() < 12 || quint8(code[0]) != 2 || code.size() != 12 + 2 * quint8(code[3]))
        return {};
    auto read = [&](int i) { return qFromLittleEndian<quint16>(code.constData() + i); };
    if (!read(1))
        return {};
    int divisor = std::lround(read(1) * 0.25 / 0.241246);
    if (divisor < 1 || divisor > 65535)
        return {};
    Pronto p;
    p.words = {0, quint16(divisor), quint16(2 + quint8(code[3])), 0, read(4), read(6)};
    for (int i = 12; i < code.size(); ++i)
        p.words.append(quint8(code[i]));
    p.words.append(read(8));
    p.words.append(read(10));
    try {
        if (parse(p.text()).toRnet() != code)
            return {};
    } catch (...) {
        return {};
    }
    return p.text();
}
} // namespace iredit
