/**
 * @file SeatModel3D.h
 * @brief Editable 3d seat geometry, highlights and movement arrows.
 */
#pragma once
#include "seating_selection.h"
#include <QColor>
#include <QImage>
#include <QVector3D>
#include <QWidget>
#include <Qt3DCore/QEntity>

/** @brief Project interfaces for Qt3DExtras. */
namespace Qt3DExtras {
class Qt3DWindow;

class QPhongMaterial;
} // namespace Qt3DExtras

/** @brief Project interfaces for Qt3DRender. */
namespace Qt3DRender {
class QRenderCapture;

class QRenderCaptureReply;

class QViewport;

class QCameraSelector;

class QPaintedTextureImage;
} // namespace Qt3DRender

namespace attendant {
/**
 * @brief Editable 3D seat geometry, highlights and movement arrows.
 */
class SeatModel3D final : public Qt3DCore::QEntity {
    Q_OBJECT
  public:
    /**
     * @brief Constructs editable 3d seat geometry, highlights and movement arrows.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit SeatModel3D(Qt3DCore::QNode *parent = nullptr);
    /**
     * @brief Updates display.
     * @param mask Bit mask selecting drawing parts or protocol flags.
     * @param axis Confirmed or requested seating axis.
     */
    void setDisplay(unsigned mask, SeatAxis axis);

  private:
    /**
     * @brief Local aggregate holding part.
     */
    struct Part {                             /**
                                               * @brief Entity retained by this instance.
                                               */
        Qt3DCore::QEntity *entity;            /**
                                               * @brief Material retained by this instance.
                                               */
        Qt3DExtras::QPhongMaterial *material; /**
                                               * @brief Mask retained by this instance.
                                               */
        unsigned mask;                        /**
                                               * @brief Role retained by this instance.
                                               */
        QString role;                         /**
                                               * @brief Gray retained by this instance.
                                               */
        QColor gray, gold /**< @brief Gold value or retained state. */;
    };

    /**
     * @brief Parts retained by this instance.
     */
    QList<Part> parts_;
    /**
     * @brief Mask retained by this instance.
     */
    unsigned mask_ = ~0u;
    /**
     * @brief Axis retained by this instance.
     */
    SeatAxis axis_ = SeatAxis::Unknown;
    /**
     * @brief Performs arrow for seat model3 d.
     * @param name Display, object or resource name.
     * @param position Position supplied by the caller.
     * @param direction Direction supplied by the caller.
     * @param mask Bit mask selecting drawing parts or protocol flags.
     * @param role Qt data role requested by the caller.
     * @param size Size of the input or requested range.
     */
    void arrow(const QString &name, const QVector3D &position, const QVector3D &direction,
               unsigned mask, const QString &role, float size = 0.45f);
    /**
     * @brief Performs curved arrow for seat model3 d.
     * @param name Display, object or resource name.
     * @param centre Centre supplied by the caller.
     * @param radius Radius supplied by the caller.
     * @param middleDegrees Middle degrees supplied by the caller.
     * @param halfSpanDegrees Half span degrees supplied by the caller.
     * @param mask Bit mask selecting drawing parts or protocol flags.
     * @param role Qt data role requested by the caller.
     * @param zeroBack Zero back supplied by the caller.
     * @param continuousClockwise Continuous clockwise supplied by the caller.
     */
    void curvedArrow(const QString &name, const QVector3D &centre, float radius,
                     float middleDegrees, float halfSpanDegrees, unsigned mask, const QString &role,
                     bool zeroBack = false, bool continuousClockwise = false);
};
} // namespace attendant
