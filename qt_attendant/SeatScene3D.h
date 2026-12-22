/**
 * @file SeatScene3D.h
 * @brief Qt3d scene, camera and screen composition for the bgm view.
 */
#pragma once
#include "SeatModel3D.h"
#include "seating_selection.h"
#include <QColor>
#include <QImage>
#include <QVector3D>
#include <QWidget>
#include <Qt3DCore/QEntity>

namespace Qt3DExtras {
class Qt3DWindow;

class QPhongMaterial;
} // namespace Qt3DExtras

namespace Qt3DRender {
class QRenderCapture;

class QRenderCaptureReply;

class QViewport;

class QCameraSelector;

class QPaintedTextureImage;
} // namespace Qt3DRender

namespace attendant {
/**
 * @brief Qt3D scene, camera and screen composition for the BGM view.
 */
class SeatScene3D final : public QWidget {
    Q_OBJECT
  public:
    /**
     * @brief Constructs qt3d scene, camera and screen composition for the bgm view.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit SeatScene3D(QWidget *parent = nullptr);
    /**
     * @brief Returns the gui enabled value.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    static bool guiEnabled();
    /**
     * @brief Updates display.
     * @param mask Bit mask selecting drawing parts or protocol flags.
     * @param axis Confirmed or requested seating axis.
     */
    void setDisplay(unsigned mask, SeatAxis axis);
    /**
     * @brief Returns model for this seat scene3 d.
     * @return The model result.
     */
    SeatModel3D *model() const;
    /**
     * @brief Requests capture.
     * @return The request capture result.
     */
    Qt3DRender::QRenderCaptureReply *requestCapture();
    // Composite the complete widget surface and the live chair in one renderer.
    /**
     * @brief Updates gui surface.
     * @param image Image supplied by the caller.
     * @param seatRect Seat rect supplied by the caller.
     */
    void setGuiSurface(const QImage &image, const QRect &seatRect);

  protected:
    /**
     * @brief Updates the view geometry after a widget resize.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void resizeEvent(QResizeEvent *event) override;

  private:
    /**
     * @brief Window retained by this instance.
     */
    Qt3DExtras::Qt3DWindow *window_;
    /**
     * @brief Model retained by this instance.
     */
    SeatModel3D *model_;
    /**
     * @brief Capture retained by this instance.
     */
    Qt3DRender::QRenderCapture *capture_;
    /**
     * @brief Seat viewport retained by this instance.
     */
    Qt3DRender::QViewport *seatViewport_;
    /**
     * @brief Seat camera retained by this instance.
     */
    Qt3DRender::QCameraSelector *seatCamera_;
    /**
     * @brief Gui texture retained by this instance.
     */
    Qt3DRender::QPaintedTextureImage *guiTexture_ = nullptr;
    /**
     * @brief Gui mode retained by this instance.
     */
    bool guiMode_ = false;
};
} // namespace attendant
