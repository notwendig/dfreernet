/**
 * @file SeatScene3D.cpp
 * @brief Qt3d scene, camera and screen composition for the bgm view.
 */
#include "SeatScene3D.h"
#include "SeatingSelection.h"
#include "internal/seat_scene_3d/functions.h"

namespace attendant {
SeatModel3D *SeatScene3D::model() const {
    return model_;
}
} // namespace attendant

namespace attendant {
SeatScene3D::SeatScene3D(QWidget *parent)
    : QWidget(parent), window_(createWindow()), model_(new SeatModel3D) {
    setObjectName("seatScene3D");
    setFocusPolicy(Qt::NoFocus);
    window_->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus |
                      Qt::WindowTransparentForInput);
    auto *container = QWidget::createWindowContainer(window_, this);
    container->setFocusPolicy(Qt::NoFocus);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(container);
    constexpr float yaw = 40 * float(M_PI) / 180, viewDistance = 7.67f;
    auto *camera = window_->camera();
    camera->setPosition({viewDistance * std::sin(yaw), 4.0f, .15f + viewDistance * std::cos(yaw)});
    camera->setViewCenter({0, 1.85f, .15f});
    camera->setUpVector({0, 1, 0});
    auto *surface = new Qt3DRender::QRenderSurfaceSelector;
    surface->setSurface(window_);
    auto *viewport = new Qt3DRender::QViewport(surface);
    viewport->setNormalizedRect({0, 0, 1, 1});
    auto *clear = new Qt3DRender::QClearBuffers(viewport);
    clear->setBuffers(Qt3DRender::QClearBuffers::ColorDepthBuffer);
    clear->setClearColor(QColor("#101b27"));
    seatViewport_ = new Qt3DRender::QViewport(clear);
    auto *selector = new Qt3DRender::QCameraSelector(seatViewport_);
    selector->setCamera(camera);
    seatCamera_ = selector;
    auto *filter = new Qt3DRender::QTechniqueFilter(selector);
    auto *key = new Qt3DRender::QFilterKey(filter);
    key->setName("renderingStyle");
    key->setValue("forward");
    filter->addMatch(key);
    auto *states = new Qt3DRender::QRenderStateSet(filter);
    auto *depth = new Qt3DRender::QDepthTest(states);
    depth->setDepthFunction(Qt3DRender::QDepthTest::Less);
    states->addRenderState(depth);
    auto *cull = new Qt3DRender::QCullFace(states);
    cull->setMode(Qt3DRender::QCullFace::Back);
    states->addRenderState(cull);
    states->addRenderState(new Qt3DRender::QMultiSampleAntiAliasing(states));
    capture_ = new Qt3DRender::QRenderCapture(states);
    window_->setActiveFrameGraph(surface);
    window_->renderSettings()->setRenderPolicy(Qt3DRender::QRenderSettings::OnDemand);
    for (const auto &position : {QVector3D(4, 7, 5), QVector3D(-4, 3, 2)}) {
        auto *lightEntity = new QEntity(model_);
        auto *light = new Qt3DRender::QPointLight(lightEntity);
        light->setColor(Qt::white);
        light->setIntensity(position.y() > 5 ? 0.55f : 0.25f);
        lightEntity->addComponent(light);
        transform(lightEntity, position);
    }
    auto *root = new QEntity;
    model_->setParent(root);
    window_->setRootEntity(root);
}
} // namespace attendant

namespace attendant {
bool SeatScene3D::guiEnabled() {
    const auto platform = QGuiApplication::platformName(),
               preference = qEnvironmentVariable("RNET_GUI3D");
    return preference == "1" || (preference != "0" && qEnvironmentVariable("RNET_SEAT3D") != "0" &&
                                 platform != "offscreen" && platform != "minimal");
}
} // namespace attendant

namespace attendant {
void SeatScene3D::setGuiSurface(const QImage &image, const QRect &seatRect) {
    if (image.isNull())
        return;
    if (!guiMode_) {
        guiMode_ = true;
        auto *root = model_->parentEntity();
        auto *seatLayer = new Qt3DRender::QLayer(root);
        seatLayer->setRecursive(true);
        model_->addComponent(seatLayer);
        auto *seatFilter = new Qt3DRender::QLayerFilter(seatViewport_);
        seatFilter->addLayer(seatLayer);
        seatCamera_->setParent(seatFilter);
        auto *gui = new QEntity(root);
        gui->setObjectName("completeGuiSurface");
        auto *guiLayer = new Qt3DRender::QLayer(root);
        gui->addComponent(guiLayer);
        auto *plane = new Qt3DExtras::QPlaneMesh(gui);
        plane->setWidth(2);
        plane->setHeight(2);
        gui->addComponent(plane);
        auto *pose = transform(gui, {});
        pose->setRotationX(90);
        auto *texture = new Qt3DRender::QTexture2D(gui);
        texture->setGenerateMipMaps(false);
        texture->setMinificationFilter(Qt3DRender::QAbstractTexture::Linear);
        texture->setMagnificationFilter(Qt3DRender::QAbstractTexture::Linear);
        guiTexture_ = new GuiTexture(texture);
        texture->addTextureImage(guiTexture_);
        auto *surfaceMaterial = new Qt3DExtras::QTextureMaterial(gui);
        surfaceMaterial->setTexture(texture);
        surfaceMaterial->setAlphaBlendingEnabled(true);
        gui->addComponent(surfaceMaterial);
        auto *camera = new Qt3DRender::QCamera(root);
        camera->setPosition({0, 0, 1});
        camera->setViewCenter({0, 0, 0});
        camera->lens()->setOrthographicProjection(-1, 1, -1, 1, .1f, 10);
        auto *viewport = new Qt3DRender::QViewport(window_->activeFrameGraph());
        auto *clear = new Qt3DRender::QClearBuffers(viewport);
        clear->setBuffers(Qt3DRender::QClearBuffers::DepthBuffer);
        auto *selector = new Qt3DRender::QCameraSelector(clear);
        selector->setCamera(camera);
        auto *filter = new Qt3DRender::QLayerFilter(selector);
        filter->addLayer(guiLayer);
        // Capture after both passes so exports include the entire interface.
        capture_ = new Qt3DRender::QRenderCapture(filter);
    }
    static_cast<GuiTexture *>(guiTexture_)->setImage(image);
    const bool visible = !seatRect.isEmpty();
    model_->setEnabled(visible);
    if (visible) {
        seatViewport_->setNormalizedRect(
            QRectF(double(seatRect.x()) / width(), double(seatRect.y()) / height(),
                   double(seatRect.width()) / width(), double(seatRect.height()) / height()));
        window_->camera()->lens()->setPerspectiveProjection(
            36, float(seatRect.width()) / qMax(1, seatRect.height()), .1f, 100);
    }
}
} // namespace attendant

namespace attendant {
void SeatScene3D::setDisplay(unsigned mask, SeatAxis axis) {
    model_->setDisplay(mask, axis);
}
} // namespace attendant

namespace attendant {
void SeatScene3D::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (!guiMode_)
        window_->camera()->lens()->setPerspectiveProjection(36, float(width()) / qMax(1, height()),
                                                            .1f, 100);
}
} // namespace attendant

namespace attendant {
Qt3DRender::QRenderCaptureReply *SeatScene3D::requestCapture() {
    return capture_->requestCapture();
}
} // namespace attendant
