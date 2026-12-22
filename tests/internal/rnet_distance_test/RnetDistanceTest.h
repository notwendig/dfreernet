/**
 * @file RnetDistanceTest.h
 * @brief Rnet distance test.
 */
#pragma once
#include "types.h"

namespace rnet::qt {
/**
 * @brief Regression fixture for rnet distance.
 */
class RnetDistanceTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies decodes total and trip metres using the test fixture.
     */
    void decodesTotalAndTripMetres();
    /**
     * @brief Verifies rejects other frames using the test fixture.
     */
    void rejectsOtherFrames();
};
} // namespace rnet::qt
