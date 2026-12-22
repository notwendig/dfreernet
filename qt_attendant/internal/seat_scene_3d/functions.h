/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "GuiTexture.h"
#include "types.h"
/**
 * @brief Performs initialize cad seat resource for the current operation.
 */
void initializeCadSeatResource();

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the cad seat document value.
 * @return The cad seat document result.
 */
const QJsonObject &cadSeatDocument();
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the vector value.
 * @param value Value to read, display or apply.
 * @return The vector result.
 */
QVector3D vector(const QJsonValue &value);
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Creates window.
 * @return The create window result.
 */
Qt3DExtras::Qt3DWindow *createWindow();
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the material value.
 * @param entity Entity supplied by the caller.
 * @param color Color supplied by the caller.
 * @return The material result.
 */
Qt3DExtras::QPhongMaterial *material(QEntity *entity, const QColor &color);
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the transform value.
 * @param entity Entity supplied by the caller.
 * @param position Position supplied by the caller.
 * @return The transform result.
 */
QTransform *transform(QEntity *entity, const QVector3D &position);
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the triangle mesh value.
 * @param entity Entity supplied by the caller.
 * @param vertices Vertices supplied by the caller.
 * @return The triangle mesh result.
 */
Qt3DRender::QGeometryRenderer *triangleMesh(QEntity *entity, const QVector<float> &vertices);
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the curved arrow head value.
 * @param entity Entity supplied by the caller.
 * @param length Byte or element count.
 * @return The curved arrow head result.
 */
Qt3DRender::QGeometryRenderer *curvedArrowHead(QEntity *entity, float length);
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Returns the role visible value.
 * @param role Qt data role requested by the caller.
 * @param mask Bit mask selecting drawing parts or protocol flags.
 * @param axis Confirmed or requested seating axis.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool roleVisible(const QString &role, unsigned mask, SeatAxis axis);
} // namespace attendant::detail_seat_scene_3d
