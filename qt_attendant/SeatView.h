/**
 * @file SeatView.h
 * @brief 2d seat drawing with confirmed part highlights and movement arrows.
 */
#pragma once
#include "seating_selection.h"
#include <QColor>
#include <QGraphicsView>
#include <QList>

class QAbstractGraphicsShapeItem;
class QGraphicsPathItem;

namespace attendant {
class SeatScene3D;

/**
 * @brief 2D seat drawing with confirmed part highlights and movement arrows.
 */
class SeatView final : public QGraphicsView {
    Q_OBJECT
  public:
    /**
     * @brief Constructs 2d seat drawing with confirmed part highlights and movement arrows.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit SeatView(QWidget *parent = nullptr);
    /**
     * @brief Updates display.
     * @param mask Bit mask selecting drawing parts or protocol flags.
     * @param axis Confirmed or requested seating axis.
     */
    void setDisplay(unsigned mask, SeatAxis axis = SeatAxis::Unknown);
    /**
     * @brief Loads reference artwork.
     * @param directory Directory supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool loadReferenceArtwork(const QString &directory = {});
    /**
     * @brief Returns reference artwork loaded for this seat view.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool referenceArtworkLoaded() const;
    /**
     * @brief Performs use shared scene for seat view.
     */
    void useSharedScene();
    /**
     * @brief Returns display mask for this seat view.
     * @return The display mask result.
     */
    unsigned displayMask() const;
    /**
     * @brief Returns display axis for this seat view.
     * @return The display axis result.
     */
    SeatAxis displayAxis() const;

  protected:
    /**
     * @brief Updates the view geometry after a widget resize.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void resizeEvent(QResizeEvent *event) override;

  private:
    /**
     * @brief Local aggregate holding part.
     */
    struct Part {                         /**
                                           * @brief Item retained by this instance.
                                           */
        QAbstractGraphicsShapeItem *item; /**
                                           * @brief Mask retained by this instance.
                                           */
        unsigned mask;
    };

    /**
     * @brief Parts retained by this instance.
     */
    QList<Part> parts_;

    /**
     * @brief Local aggregate holding reference part.
     */
    struct ReferencePart {                                                  /**
                                                                             * @brief Item retained by this instance.
                                                                             */
        QGraphicsPathItem *item;                                            /**
                                                                             * @brief Gray retained by this instance.
                                                                             */
        QColor gray, yellow /**< @brief Yellow value or retained state. */; /**
                                                                             * @brief Mask retained
                                                                             * by this instance.
                                                                             */
        unsigned mask;                                                      /**
                                                                             * @brief Arrow retained by this instance.
                                                                             */
        bool arrow = false, backArrow /**< @brief Back arrow value or retained state. */ =
                                false; /**
                                        * @brief Motion retained by this instance.
                                        */
        QString motion;
    };

    /**
     * @brief Reference retained by this instance.
     */
    QList<ReferencePart> reference_;
    /**
     * @brief Display retained by this instance.
     */
    unsigned display_ = 0;
    /**
     * @brief Axis retained by this instance.
     */
    SeatAxis axis_ = SeatAxis::Unknown;
    /**
     * @brief Scene3d retained by this instance.
     */
    SeatScene3D *scene3d_ = nullptr;
};
} // namespace attendant
