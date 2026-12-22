/**
 * @file SeatModel3D.cpp
 * @brief Editable 3d seat geometry, highlights and movement arrows.
 */
#include "SeatModel3D.h"
#include "SeatingSelection.h"
#include "internal/seat_scene_3d/functions.h"

namespace attendant {
void SeatModel3D::arrow(const QString &name, const QVector3D &position, const QVector3D &direction,
                        unsigned mask, const QString &role, float size) {
    auto *entity = new QEntity(this);
    entity->setObjectName(name);
    entity->setProperty("shaftRadius", arrowShaftRadius);
    entity->setProperty("headLength", arrowHeadLength);
    entity->setProperty("headRadius", arrowHeadRadius);
    auto *pose = transform(entity, position);
    pose->setRotation(QQuaternion::rotationTo(QVector3D(0, 1, 0), direction));
    size *= 1.18f;
    Qt3DExtras::QPhongMaterial *color = nullptr;
    for (int sign : {-1, 1}) {
        // Two independent one-way arrows; the inner shaft ends leave a
        // visible gap of 28% of the enlarged symbol size.
        auto *shaft = new QEntity(entity);
        auto *cylinder = new Qt3DExtras::QCylinderMesh(shaft);
        cylinder->setRadius(arrowShaftRadius);
        cylinder->setLength(size * 0.22f);
        cylinder->setRings(2);
        cylinder->setSlices(12);
        shaft->addComponent(cylinder);
        transform(shaft, {0, sign * size * 0.25f, 0});
        auto *shaftColor = material(shaft, arrowRed);
        shaftColor->setAmbient(arrowRed.darker(150));
        shaftColor->setSpecular(Qt::black);
        if (!color)
            color = shaftColor;
        auto *tip = new QEntity(entity);
        auto *cone = new Qt3DExtras::QConeMesh(tip);
        cone->setBottomRadius(arrowHeadRadius);
        cone->setTopRadius(0);
        cone->setLength(arrowHeadLength);
        cone->setRings(2);
        cone->setSlices(16);
        tip->addComponent(cone);
        auto *pose = transform(tip, QVector3D(0, sign * (size * .30f + arrowHeadLength / 2), 0));
        if (sign < 0)
            pose->setRotationX(180);
        auto *tipColor = material(tip, arrowRed);
        tipColor->setAmbient(arrowRed.darker(150));
        tipColor->setSpecular(Qt::black);
    }
    parts_.append({entity, color, mask, role, arrowRed, arrowRed});
}
} // namespace attendant

namespace attendant {
void SeatModel3D::curvedArrow(const QString &name, const QVector3D &centre, float radius,
                              float middleDegrees, float halfSpanDegrees, unsigned mask,
                              const QString &role, bool zeroBack, bool continuousClockwise) {
    const float tipLength = arrowHeadLength, shaftRadius = arrowShaftRadius;
    auto *entity = new QEntity(this);
    entity->setObjectName(name);
    auto *pose = transform(entity, centre);
    if (zeroBack)
        pose->setRotation(QQuaternion::fromAxisAndAngle(0, 1, 0, 180));
    entity->setProperty("zeroDirection", zeroBack ? QVector3D(0, 0, -1) : QVector3D(0, 0, 1));
    entity->setProperty("shaftRadius", arrowShaftRadius);
    entity->setProperty("headLength", arrowHeadLength);
    entity->setProperty("headRadius", arrowHeadRadius);
    entity->setProperty("curved", true);
    entity->setProperty("arcRadius", radius);
    const float sweepDegrees =
        continuousClockwise ? halfSpanDegrees * 2 - 360 : halfSpanDegrees * 2;
    entity->setProperty("middleDegrees", middleDegrees);
    entity->setProperty("arcSpanDegrees", std::abs(sweepDegrees));
    entity->setProperty("sweepDegrees", sweepDegrees);
    entity->setProperty("singleDirection", false);
    entity->setProperty("rotationDirection", "bidirectional");
    entity->setProperty("startDegrees", middleDegrees - halfSpanDegrees);
    entity->setProperty("endDegrees", middleDegrees + halfSpanDegrees);
    const float middle = middleDegrees * float(M_PI) / 180;
    const auto point = [radius](float angle) {
        return QVector3D(0, radius * std::sin(angle), radius * std::cos(angle));
    };
    Qt3DExtras::QPhongMaterial *color = nullptr;
    const auto addShaft = [&](float start, float end, int segments) {
        for (int i = 0; i < segments; ++i) {
            const auto from = point(start + (end - start) * i / segments),
                       to = point(start + (end - start) * (i + 1) / segments);
            auto *shaft = new QEntity(entity);
            auto *mesh = new Qt3DExtras::QCylinderMesh(shaft);
            mesh->setRadius(shaftRadius);
            mesh->setLength((to - from).length() + .004f);
            mesh->setRings(2);
            mesh->setSlices(12);
            shaft->addComponent(mesh);
            auto *pose = transform(shaft, (from + to) / 2);
            pose->setRotation(QQuaternion::rotationTo({0, 1, 0}, (to - from).normalized()));
            auto *surface = material(shaft, arrowRed);
            surface->setAmbient(arrowRed.darker(150));
            surface->setSpecular(Qt::black);
            if (!color)
                color = surface;
        }
    };
    const auto addTip = [&](float angle, int travelSign, int sign) {
        const QVector3D direction = travelSign * QVector3D(0, std::cos(angle), -std::sin(angle));
        auto *tip = new QEntity(entity);
        tip->setObjectName(sign > 0 ? "curvedTipPositive" : "curvedTipNegative");
        tip->setProperty("motionDirection", direction);
        tip->addComponent(curvedArrowHead(tip, tipLength));
        auto *pose = transform(tip, point(angle) - direction * tipLength / 2);
        pose->setRotation(QQuaternion::rotationTo({0, 1, 0}, direction));
        auto *surface = material(tip, arrowRed);
        surface->setAmbient(arrowRed.darker(150));
        surface->setSpecular(Qt::black);
    };
    const float radians = float(M_PI) / 180;
    const float tipAngle = tipLength / radius;
    if (continuousClockwise) {
        const float start = middle - halfSpanDegrees * radians;
        const float end = start + sweepDegrees * radians;
        addShaft(start - tipAngle, end + tipAngle, 64);
        addTip(start, 1, -1);
        addTip(end, -1, 1);
    } else {
        for (int sign : {-1, 1}) {
            const float end = middle + sign * halfSpanDegrees * radians;
            addShaft(middle + sign * 7 * radians, end - sign * tipAngle, 16);
            addTip(end, sign, sign);
        }
    }
    parts_.append({entity, color, mask, role, arrowRed, arrowRed});
}
} // namespace attendant

namespace attendant {
SeatModel3D::SeatModel3D(Qt3DCore::QNode *parent) : QEntity(parent) {
    setObjectName("seatModel3D");
    const auto &cad = cadSeatDocument();
    setProperty("geometrySource", cad.value("source").toString());
    setProperty("geometrySourceSha256", cad.value("sourceSha256").toString());
    setProperty("cadBodyCount", cad.value("parts").toArray().size());
    QHash<QString, QEntity *> groups;
    const auto applyPose = [](QEntity *entity, const QJsonObject &part) {
        auto *pose = transform(entity, vector(part.value("position")));
        const auto q = part.value("rotation").toArray();
        pose->setRotation(QQuaternion(float(q[0].toDouble()), float(q[1].toDouble()),
                                      float(q[2].toDouble()), float(q[3].toDouble()))
                              .normalized());
    };
    for (const auto &value : cad.value("groups").toArray()) {
        const auto group = value.toObject();
        const auto parent = group.value("parent").toString();
        auto *entity = new QEntity(parent.isEmpty() ? this : groups.value(parent));
        entity->setObjectName(group.value("name").toString());
        applyPose(entity, group);
        groups.insert(entity->objectName(), entity);
    }
    for (const auto &value : cad.value("parts").toArray()) {
        const auto part = value.toObject();
        auto *entity = new QEntity(groups.value(part.value("parent").toString()));
        entity->setObjectName(part.value("name").toString());
        entity->setProperty("cadBody", part.value("cadName").toString());
        applyPose(entity, part);
        const auto data = part.value("vertices").toArray();
        if (data.isEmpty() || data.size() % 18)
            qFatal("Invalid FreeCAD mesh triangle data");
        QVector<float> vertices;
        vertices.reserve(data.size());
        for (const auto &v : data)
            vertices.append(float(v.toDouble()));
        float front = vertices[2], rear = vertices[2], top = vertices[1], bottom = vertices[1],
              halfWidth = 0;
        for (qsizetype i = 0; i < vertices.size(); i += 6) {
            halfWidth = std::max(halfWidth, std::abs(vertices[i]));
            front = std::max(front, vertices[i + 2]);
            rear = std::min(rear, vertices[i + 2]);
            top = std::max(top, vertices[i + 1]);
            bottom = std::min(bottom, vertices[i + 1]);
        }
        entity->setProperty("frontEdge", front);
        entity->setProperty("rearEdge", rear);
        entity->setProperty("topEdge", top);
        entity->setProperty("bottomEdge", bottom);
        entity->setProperty("halfWidth", halfWidth);
        entity->addComponent(triangleMesh(entity, vertices));
        const QColor gray(part.value("gray").toString()), gold(part.value("gold").toString());
        auto *surface = material(entity, gray);
        if (part.value("seam").toBool())
            surface->setSpecular(Qt::black);
        parts_.append({entity, surface, unsigned(part.value("mask").toInt()),
                       part.value("role").toString(), gray, gold});
    }
    const auto anchors = cad.value("anchors").toObject();
    const auto seatPosition = vector(anchors.value("seatPosition"));
    for (const auto &side : {QString("left"), QString("right")}) {
        const auto position =
            groups.value(side + "FootPivot")->componentsOfType<QTransform>().first()->translation();
        const unsigned mask = side == "left" ? 16 : 8;
        auto *plate = findChild<QEntity *>(side + "Footplate");
        const auto local = plate->componentsOfType<QTransform>().first()->translation();
        const float rear = plate->property("rearEdge").toFloat(),
                    front = plate->property("frontEdge").toFloat();
        curvedArrow(side + "FootArrow",
                    position + local +
                        QVector3D(0, plate->property("topEdge").toFloat() + .08f, rear),
                    front - rear, 45, 45, mask, "foot");
    }
    arrow("legLengthArrow", {seatPosition.x(), .9f, .85f}, {0, 1, 0}, 8, "length", .6f);
    arrow("liftArrow",
          {seatPosition.x(), float(anchors.value("seatTop").toDouble()) + .6f, seatPosition.z()},
          {0, 1, 0}, 32, {}, .7f);
    auto *back = findChild<QEntity *>("backrest");
    const auto *backPose = groups.value("backrestPivot")->componentsOfType<QTransform>().first();
    const auto backLocal = back->componentsOfType<QTransform>().first()->translation();
    const auto backAxis = backPose->translation() +
                          backPose->rotation().rotatedVector(
                              backLocal + QVector3D(0, back->property("bottomEdge").toFloat(), 0));
    const float backHeight =
        back->property("topEdge").toFloat() - back->property("bottomEdge").toFloat();
    const float backHalfWidth = back->property("halfWidth").toFloat();
    curvedArrow("reclineArrow", backAxis + QVector3D(backHalfWidth + .25f, 0, 0), backHeight / 2,
                55, 55, 1, "recline", true);
    auto *seat = findChild<QEntity *>("seat");
    auto *support = findChild<QEntity *>("leftLegSupport"),
         *extension = findChild<QEntity *>("leftLegExtension");
    const auto supportPosition = support->componentsOfType<QTransform>().first()->translation();
    const auto extensionPosition = extension->componentsOfType<QTransform>().first()->translation();
    const float upper = supportPosition.y() + support->property("topEdge").toFloat();
    const float lower = extensionPosition.y() + extension->property("bottomEdge").toFloat();
    curvedArrow("legrestArrow", {seatPosition.x(), upper, supportPosition.z()}, (upper - lower) / 2,
                45, 135, 24, "legrestMotion", true, true);
    const float rear = seat->property("rearEdge").toFloat(),
                front = seat->property("frontEdge").toFloat();
    curvedArrow("tiltArrow",
                {seatPosition.x(), float(anchors.value("seatTop").toDouble()) + .12f,
                 seatPosition.z() + rear},
                front - rear, 45, 45, 2, {});
    setDisplay(0, SeatAxis::Unknown);
}
} // namespace attendant

namespace attendant {
void SeatModel3D::setDisplay(unsigned mask, SeatAxis axis) {
    if (mask > 63)
        mask = 0;
    if (mask == mask_ && axis == axis_)
        return;
    mask_ = mask;
    axis_ = axis;
    for (const auto &part : parts_) {
        const bool selected = bool(mask & part.mask) && roleVisible(part.role, mask, axis);
        if (part.entity->objectName().endsWith("Arrow"))
            part.entity->setEnabled(selected);
        else {
            const auto color = selected ? part.gold : part.gray;
            part.material->setDiffuse(color);
            part.material->setAmbient(color.darker(350));
        }
    }
}
} // namespace attendant
