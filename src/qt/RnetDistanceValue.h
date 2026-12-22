/**
 * @file RnetDistanceValue.h
 * @brief Measured total and trip distance with a validity flag.
 */
#pragma once
#include <QByteArray>
#include <QtGlobal>

namespace rnet::qt {
/**
 * @brief Measured total and trip distance with a validity flag.
 */
struct RnetDistanceValue {
    /**
     * @brief Total metres retained by this instance.
     */
    quint32 totalMetres = 0;
    /**
     * @brief Trip metres retained by this instance.
     */
    quint32 tripMetres = 0;
    /**
     * @brief Valid retained by this instance.
     */
    bool valid = false;
};
} // namespace rnet::qt
