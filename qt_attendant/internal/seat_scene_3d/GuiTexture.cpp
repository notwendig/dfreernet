/**
 * @file GuiTexture.cpp
 * @brief Painted qt3d texture for a bgm screen panel.
 */
#include "GuiTexture.h"
#include "functions.h"

namespace attendant::detail_seat_scene_3d {
GuiTexture::GuiTexture(Qt3DCore::QNode *parent) : QPaintedTextureImage(parent) {}

void GuiTexture::setImage(const QImage &image) {
    if (image_ == image)
        return;
    image_ = image;
    setSize(image.size());
    update();
}

void GuiTexture::paint(QPainter *painter) {
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    // The texture uses physical pixels; widget snapshots carry a DPR.
    painter->drawImage(QRect(QPoint(), size()), image_);
}
} // namespace attendant::detail_seat_scene_3d
