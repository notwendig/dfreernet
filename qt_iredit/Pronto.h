/**
 * @file Pronto.h
 * @brief Parsed pronto infrared timing data and its display representation.
 */
#pragma once
#include <QByteArray>
#include <QString>
#include <QVector>

namespace iredit {
/**
 * @brief Parsed Pronto infrared timing data and its display representation.
 */
struct Pronto {
    /**
     * @brief Words retained by this instance.
     */
    QVector<quint16> words;
    /**
     * @brief Returns text for this pronto.
     * @return The text result.
     */
    QString text() const;
    /**
     * @brief Returns frequency for this pronto.
     * @return The frequency result.
     */
    double frequency() const;
    /**
     * @brief Returns pairs for this pronto.
     * @return The pairs result.
     */
    int pairs() const;
    /**
     * @brief Parses pronto.
     * @param text Input or display text.
     * @return The parse result.
     */
    static Pronto parse(const QString &text);
    /**
     * @brief Returns to rnet for this pronto.
     * @return The to rnet result.
     */
    QByteArray toRnet() const;
    /**
     * @brief Returns the from rnet value.
     * @param code Protocol code or raw value.
     * @return The from rnet result.
     */
    static QString fromRnet(const QByteArray &code);
};
} // namespace iredit
