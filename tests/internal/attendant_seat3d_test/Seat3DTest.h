/**
 * @file Seat3DTest.h
 * @brief Seat3 dtest.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for seat3 d.
 */
class Seat3DTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies braces are closer and legrests use one centered double ended arrow using the
     * test fixture.
     */
    void bracesAreCloserAndLegrestsUseOneCenteredDoubleEndedArrow();
    /**
     * @brief Verifies all arrows are red and use lift thickness and back arc uses its lower axis
     * using the test fixture.
     */
    void allArrowsAreRedAndUseLiftThicknessAndBackArcUsesItsLowerAxis();
    /**
     * @brief Verifies tilt is centered and footplate arcs fold backwards using the test fixture.
     */
    void tiltIsCenteredAndFootplateArcsFoldBackwards();
    /**
     * @brief Verifies lift and leg length arrows are centered on their surfaces using the test
     * fixture.
     */
    void liftAndLegLengthArrowsAreCenteredOnTheirSurfaces();
    /**
     * @brief Verifies geometry comes from the editable free cad file and has valid surface normals
     * using the test fixture.
     */
    void geometryComesFromTheEditableFreeCadFileAndHasValidSurfaceNormals();
    /**
     * @brief Verifies platforms share geometry and remain parallel in three dimensions using the
     * test fixture.
     */
    void platformsShareGeometryAndRemainParallelInThreeDimensions();
    /**
     * @brief Verifies selection highlights only the requested plate and correct motion using the
     * test fixture.
     */
    void selectionHighlightsOnlyTheRequestedPlateAndCorrectMotion();
};
