/**
 * @file GuiTexture.h
 * @brief Painted qt3d texture for a bgm screen panel.
 */
#pragma once
#include "types.h"

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Painted Qt3D texture for a BGM screen panel.
 */
class GuiTexture final : public Qt3DRender::QPaintedTextureImage {
  public:
    /**
     * @brief Constructs painted qt3d texture for a bgm screen panel.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit GuiTexture(Qt3DCore::QNode *parent);
    /**
     * @brief Updates image.
     * @param image Image supplied by the caller.
     */
    void setImage(const QImage &image);

  protected:
    /**
     * @brief Paints gui texture.
     * @param painter Painter supplied by the caller.
     */
    void paint(QPainter *painter) override;

  private:
    /**
     * @brief Image retained by this instance.
     */
    QImage image_;
};
} // namespace attendant::detail_seat_scene_3d
