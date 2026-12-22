/**
 * @file seat_scene_3d.cpp
 * @brief Seat scene 3d operations.
 */
#include "SeatModel3D.h"
#include "SeatScene3D.h"
#include "internal/seat_scene_3d/functions.h"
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

// Explicitly reference the resource initializer: this renderer is a static library.
void initializeCadSeatResource() {
    Q_INIT_RESOURCE(attendant_cad_seat);
}

namespace attendant {
/** @brief Implementation details for attendant::detail_seat_scene_3d. */
namespace detail_seat_scene_3d {

const QJsonObject &cadSeatDocument() {
    static const QJsonObject document = [] {
        initializeCadSeatResource();
        QFile file(":/attendant/bgm-seat.json");
        if (!file.open(QIODevice::ReadOnly))
            qFatal("Embedded FreeCAD seat is missing");
        const auto data = QJsonDocument::fromJson(file.readAll()).object();
        if (data.value("version").toInt() != 1 || data.value("parts").toArray().size() != 15)
            qFatal("Invalid embedded FreeCAD seat");
        return data;
    }();
    return document;
}

QVector3D vector(const QJsonValue &value) {
    const auto a = value.toArray();
    return {float(a[0].toDouble()), float(a[1].toDouble()), float(a[2].toDouble())};
}

using Qt3DCore::QEntity;
using Qt3DCore::QTransform;

Qt3DExtras::Qt3DWindow *createWindow() {
    // Keep graphics API and renderer backend aligned (Qt 6 defaults to RHI).
    if (qEnvironmentVariableIsEmpty("QT3D_RENDERER"))
        qputenv("QT3D_RENDERER", "opengl");
    auto *window = new Qt3DExtras::Qt3DWindow(
        nullptr, qEnvironmentVariable("QT3D_RENDERER") == "opengl" ? Qt3DRender::API::OpenGL
                                                                   : Qt3DRender::API::RHI);
    auto format = window->format();
    format.setDepthBufferSize(24);
    format.setSamples(4);
    window->setFormat(format);
    return window;
}

Qt3DExtras::QPhongMaterial *material(QEntity *entity, const QColor &color) {
    auto *result = new Qt3DExtras::QPhongMaterial(entity);
    result->setDiffuse(color);
    result->setAmbient(color.darker(350));
    result->setSpecular(QColor("#242b32"));
    result->setShininess(28);
    entity->addComponent(result);
    return result;
}

QTransform *transform(QEntity *entity, const QVector3D &position) {
    auto *result = new QTransform(entity);
    result->setTranslation(position);
    entity->addComponent(result);
    return result;
}

Qt3DRender::QGeometryRenderer *triangleMesh(QEntity *entity, const QVector<float> &vertices) {
    auto *geometry = new Qt3DCore::QGeometry(entity);
    auto *buffer = new Qt3DCore::QBuffer(geometry);
    buffer->setData(QByteArray(reinterpret_cast<const char *>(vertices.constData()),
                               vertices.size() * int(sizeof(float))));
    for (int i = 0; i < 2; ++i) {
        auto *attribute = new Qt3DCore::QAttribute(geometry);
        attribute->setName(i == 0 ? Qt3DCore::QAttribute::defaultPositionAttributeName()
                                  : Qt3DCore::QAttribute::defaultNormalAttributeName());
        attribute->setVertexBaseType(Qt3DCore::QAttribute::Float);
        attribute->setVertexSize(3);
        attribute->setAttributeType(Qt3DCore::QAttribute::VertexAttribute);
        attribute->setBuffer(buffer);
        attribute->setByteStride(6 * sizeof(float));
        attribute->setByteOffset(i * 3 * sizeof(float));
        attribute->setCount(vertices.size() / 6);
        geometry->addAttribute(attribute);
    }
    auto *mesh = new Qt3DRender::QGeometryRenderer(entity);
    mesh->setGeometry(geometry);
    mesh->setPrimitiveType(Qt3DRender::QGeometryRenderer::Triangles);
    mesh->setVertexCount(vertices.size() / 6);
    return mesh;
}

Qt3DRender::QGeometryRenderer *curvedArrowHead(QEntity *entity, float length) {
    // One triangular prism gives each arrow a single, unambiguous tip.
    const float thickness = arrowShaftRadius, width = arrowHeadRadius;
    const QVector3D points[] = {
        {thickness, length / 2, 0},       {thickness, -length / 2, width},
        {thickness, -length / 2, -width}, {-thickness, length / 2, 0},
        {-thickness, -length / 2, width}, {-thickness, -length / 2, -width}};
    const int faces[][3] = {{0, 1, 2}, {3, 5, 4}, {0, 3, 4}, {0, 4, 1},
                            {1, 4, 5}, {1, 5, 2}, {2, 5, 3}, {2, 3, 0}};
    QVector<float> vertices;
    for (const auto &face : faces) {
        const auto normal = QVector3D::crossProduct(points[face[1]] - points[face[0]],
                                                    points[face[2]] - points[face[0]])
                                .normalized();
        for (int index : face) {
            const auto &p = points[index];
            vertices << p.x() << p.y() << p.z() << normal.x() << normal.y() << normal.z();
        }
    }
    return triangleMesh(entity, vertices);
}

bool roleVisible(const QString &role, unsigned mask, SeatAxis axis) {
    const bool legs = axis == SeatAxis::Legrest || axis == SeatAxis::LegLength;
    if (role == "foot")
        return !legs && !(mask & ~24u);
    if (role == "legs")
        return legs;
    if (role == "legrestMotion")
        return axis == SeatAxis::Legrest;
    if (role == "length")
        return axis == SeatAxis::LegLength;
    if (role == "elevate")
        return axis == SeatAxis::Legrest;
    if (role == "recline")
        return mask == 1;
    return true;
}
} // namespace detail_seat_scene_3d

using namespace detail_seat_scene_3d;

} // namespace attendant
