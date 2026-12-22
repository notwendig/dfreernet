#pragma once
#include "seating_selection.hpp"
#include <Qt3DCore/QEntity>
#include <QWidget>
#include <QColor>
#include <QVector3D>
#include <QImage>

namespace Qt3DExtras {class Qt3DWindow;class QPhongMaterial;}
namespace Qt3DRender {class QRenderCapture;class QRenderCaptureReply;class QViewport;class QCameraSelector;class QPaintedTextureImage;}
namespace attendant {
class SeatModel3D final : public Qt3DCore::QEntity {
    Q_OBJECT
public:
    explicit SeatModel3D(Qt3DCore::QNode *parent=nullptr);
    void setDisplay(unsigned mask,SeatAxis axis,bool legrestDownVisible=true);
private:
    struct Part {Qt3DCore::QEntity *entity;Qt3DExtras::QPhongMaterial *material;unsigned mask;QString role;QColor gray,gold;};
    QList<Part> parts_;
    unsigned mask_=~0u;
    SeatAxis axis_=SeatAxis::Unknown;
    bool legrestDownVisible_=true;
    void arrow(const QString &name,const QVector3D &position,const QVector3D &direction,unsigned mask,const QString &role,float size=0.45f);
    void curvedArrow(const QString &name,const QVector3D &centre,float radius,float middleDegrees,
                     float halfSpanDegrees,unsigned mask,const QString &role,bool zeroBack=false,bool continuousClockwise=false);
};
class SeatScene3D final : public QWidget {
    Q_OBJECT
public:
    explicit SeatScene3D(QWidget *parent=nullptr);
    static bool guiEnabled();
    void setDisplay(unsigned mask,SeatAxis axis,bool legrestDownVisible=true);
    SeatModel3D *model() const {return model_;}
    Qt3DRender::QRenderCaptureReply *requestCapture();
    // Composite the complete widget surface and the live chair in one renderer.
    void setGuiSurface(const QImage &image,const QRect &seatRect);
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    Qt3DExtras::Qt3DWindow *window_;
    SeatModel3D *model_;
    Qt3DRender::QRenderCapture *capture_;
    Qt3DRender::QViewport *seatViewport_;
    Qt3DRender::QCameraSelector *seatCamera_;
    Qt3DRender::QPaintedTextureImage *guiTexture_=nullptr;
    bool guiMode_=false;
};
}
