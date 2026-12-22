/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../SeatModel3D.h"
#include "../../SeatScene3D.h"
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QQuaternion>
#include <QResizeEvent>
#include <QSurfaceFormat>
#include <QVBoxLayout>
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QConeMesh>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QPlaneMesh>
#include <Qt3DExtras/QTextureMaterial>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QCameraLens>
#include <Qt3DRender/QCameraSelector>
#include <Qt3DRender/QClearBuffers>
#include <Qt3DRender/QCullFace>
#include <Qt3DRender/QDepthTest>
#include <Qt3DRender/QFilterKey>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QLayer>
#include <Qt3DRender/QLayerFilter>
#include <Qt3DRender/QMultiSampleAntiAliasing>
#include <Qt3DRender/QPaintedTextureImage>
#include <Qt3DRender/QPointLight>
#include <Qt3DRender/QRenderCapture>
#include <Qt3DRender/QRenderSettings>
#include <Qt3DRender/QRenderStateSet>
#include <Qt3DRender/QRenderSurfaceSelector>
#include <Qt3DRender/QTechniqueFilter>
#include <Qt3DRender/QTexture>
#include <Qt3DRender/QViewport>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace attendant::detail_seat_scene_3d {
class GuiTexture;

/**
 * @brief Arrow shaft radius shared by this implementation.
 */
inline constexpr float arrowShaftRadius = .7f * 1.18f * .055f;
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Arrow head length shared by this implementation.
 */
inline constexpr float arrowHeadLength = .7f * 1.18f * .30f;
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Arrow head radius shared by this implementation.
 */
inline constexpr float arrowHeadRadius = .7f * 1.18f * .15f;
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
/**
 * @brief Arrow red shared by this implementation.
 */
inline const QColor arrowRed{"#e60808"};
} // namespace attendant::detail_seat_scene_3d

namespace attendant::detail_seat_scene_3d {
using Qt3DCore::QEntity;

using Qt3DCore::QTransform;
} // namespace attendant::detail_seat_scene_3d

// namespace attendant

namespace attendant {
namespace detail_seat_scene_3d {}
using namespace detail_seat_scene_3d;

namespace detail_seat_scene_3d {}
using namespace detail_seat_scene_3d;
} // namespace attendant
