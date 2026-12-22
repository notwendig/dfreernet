/**
 * @file SeatView.cpp
 * @brief 2d seat drawing with confirmed part highlights and movement arrows.
 */
#include "SeatView.h"
#include "SeatModel3D.h"
#include "SeatScene3D.h"
#include "SeatingSelection.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsScene>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainterPath>
#include <QResizeEvent>
#include <cmath>

namespace attendant {
SeatView::SeatView(QWidget *parent) : QGraphicsView(parent) {
    setScene(new QGraphicsScene(this));
    setSceneRect(0, 0, 300, 275);
    setRenderHint(QPainter::Antialiasing);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setStyleSheet("background: transparent; border: none;");
    setFocusPolicy(Qt::NoFocus);
    setMinimumSize(170, 180);
    // Original vector drawing; no handbook image is copied into the app.
    scene()->addRect(0, 0, 300, 275, Qt::NoPen, QColor("#101b27"));
    const QPen edge(QColor("#758292"), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    auto polygon = [&](std::initializer_list<QPointF> points, unsigned mask) {
        auto *item = scene()->addPolygon(QPolygonF(QList<QPointF>(points)), edge);
        parts_.append({item, mask});
        return item;
    };
    // Axis Display is a six-bit picture mask, independent of axis name/code.
    const unsigned back = 1, tiltArrow = 2, seat = 4, right = 8, left = 16, liftArrow = 32;
    polygon({{117, 238}, {185, 229}, {222, 242}, {154, 253}}, 0); // base
    polygon({{150, 186}, {168, 184}, {168, 237}, {150, 240}}, 0);
    polygon({{157, 185}, {166, 183}, {166, 217}, {157, 219}}, 0);
    QPainterPath backrest;
    backrest.moveTo(174, 135);
    backrest.lineTo(182, 48);
    backrest.cubicTo(184, 27, 204, 24, 228, 28);
    backrest.cubicTo(249, 31, 255, 41, 251, 59);
    backrest.lineTo(235, 149);
    backrest.cubicTo(218, 159, 194, 152, 174, 135);
    backrest.closeSubpath();
    auto *backItem = scene()->addPath(backrest, edge);
    parts_.append({backItem, back});
    QPainterPath seams;
    seams.moveTo(199, 34);
    seams.cubicTo(188, 65, 191, 116, 186, 139);
    seams.moveTo(194, 89);
    seams.lineTo(237, 98);
    scene()->addPath(seams, QPen(QColor("#657384"), 1.5));
    polygon({{84, 153}, {174, 137}, {233, 151}, {145, 170}}, seat);
    polygon({{84, 153}, {145, 170}, {145, 188}, {86, 173}}, seat);
    polygon({{145, 170}, {233, 151}, {231, 170}, {145, 188}}, seat);
    polygon({{91, 178}, {109, 182}, {98, 212}, {81, 208}}, right);
    polygon({{122, 186}, {141, 191}, {130, 222}, {112, 217}}, left);
    polygon({{81, 208}, {98, 212}, {89, 237}, {73, 231}}, right);
    polygon({{112, 217}, {130, 222}, {121, 246}, {105, 241}}, left);
    polygon({{47, 231}, {73, 225}, {101, 234}, {75, 243}}, right);
    polygon({{47, 231}, {75, 243}, {75, 251}, {47, 239}}, right);
    polygon({{78, 244}, {105, 236}, {134, 246}, {107, 257}}, left);
    polygon({{78, 244}, {107, 257}, {107, 265}, {78, 252}}, left);
    // Direction symbols describe the UI, not measured travel or limit status.
    polygon({{29, 105}, {17, 123}, {25, 123}, {25, 145}, {33, 145}, {33, 123}, {41, 123}},
            liftArrow);
    polygon({{29, 190}, {17, 172}, {25, 172}, {25, 150}, {33, 150}, {33, 172}, {41, 172}},
            liftArrow);
    QPainterPath tilt;
    tilt.moveTo(50, 110);
    tilt.cubicTo(50, 75, 72, 51, 105, 48);
    tilt.lineTo(105, 39);
    tilt.lineTo(123, 52);
    tilt.lineTo(105, 65);
    tilt.lineTo(105, 56);
    tilt.cubicTo(77, 59, 58, 80, 58, 110);
    tilt.closeSubpath();
    parts_.append({scene()->addPath(tilt, edge), tiltArrow});
    for (const auto &part : parts_)
        part.item->setData(0, part.mask);
    setDisplay(0);
    const auto platform = QGuiApplication::platformName(),
               preference = qEnvironmentVariable("RNET_SEAT3D");
    const bool sharedScene =
        window()->objectName() == "attendantWindow" && SeatScene3D::guiEnabled();
    if (!sharedScene && (preference == "1" ||
                         (preference != "0" && platform != "offscreen" && platform != "minimal"))) {
        scene3d_ = new SeatScene3D(viewport());
        scene3d_->setGeometry(viewport()->rect());
        scene3d_->show();
    }
}

void SeatView::setDisplay(unsigned mask, SeatAxis axis) {
    if (mask > 63)
        mask = 0;
    display_ = mask;
    axis_ = axis;
    if (scene3d_)
        scene3d_->setDisplay(mask, axis);
    for (const auto &part : parts_) {
        const bool selected = part.mask & mask;
        part.item->setData(1, selected);
        part.item->setBrush(QColor(selected ? "#edf431" : "#a7b1bd"));
        part.item->setPen(QPen(QColor(selected ? "#b7c222" : "#758292"), 2, Qt::SolidLine,
                               Qt::RoundCap, Qt::RoundJoin));
    }
    for (const auto &part : reference_) {
        const bool selected = part.backArrow ? mask == 1 : bool(part.mask & mask);
        const bool legs = axis == SeatAxis::Legrest || axis == SeatAxis::LegLength;
        const bool motion = part.motion == "foot"     ? !legs && !(mask & ~24u)
                            : part.motion == "legs"   ? legs
                            : part.motion == "length" ? axis == SeatAxis::LegLength
                                                      : true;
        part.item->setBrush(selected ? part.yellow : part.gray);
        part.item->setVisible(!part.arrow || (selected && motion));
        part.item->setData(1, selected);
    }
}

bool SeatView::loadReferenceArtwork(const QString &directory) {
    if (referenceArtworkLoaded())
        return true;
    QString folder = directory;
    if (folder.isEmpty()) {
        folder = qEnvironmentVariable("RNET_SEATING_ARTWORK");
        if (folder.isEmpty()) {
            folder = QCoreApplication::applicationDirPath() + "/attendant-seating-artwork";
            if (!QDir(folder).exists())
                folder = QCoreApplication::applicationDirPath() + "/../attendant-seating-artwork";
        }
    }
    QFile file(folder + "/seating-vectors.json");
    if (!file.open(QIODevice::ReadOnly) || file.size() > 2 * 1024 * 1024)
        return false;
    const auto document = QJsonDocument::fromJson(file.readAll()).object();
    const auto layers = document.value("layers").toArray();
    if (document.value("version").toInt() != 1 || layers.isEmpty() || layers.size() > 64)
        return false;

    /**
     * @brief Local aggregate holding vector.
     * @note This aggregate is local to its operation and has no independent interface.
     */
    struct Vector {                                                         /**
                                                                             * @brief Path retained by this instance.
                                                                             */
        QPainterPath path;                                                  /**
                                                                             * @brief Gray retained by this instance.
                                                                             */
        QColor gray, yellow /**< @brief Yellow value or retained state. */; /**
                                                                             * @brief Mask retained
                                                                             * by this instance.
                                                                             */
        unsigned mask;                                                      /**
                                                                             * @brief Arrow retained by this instance.
                                                                             */
        bool arrow,
            backArrow /**< @brief Back arrow value or retained state. */; /**
                                                                           * @brief Name retained by
                                                                           * this instance.
                                                                           */
        QString name, motion /**< @brief Motion value or retained state. */;
    };

    QList<Vector> vectors;
    for (const auto &value : layers) {
        const auto layer = value.toObject();
        const int mask = layer.value("mask").toInt();
        const QColor gray(layer.value("gray").toString()), yellow(layer.value("yellow").toString());
        const auto commands = layer.value("commands").toArray();
        if (!QList<int>{1, 2, 4, 8, 16, 32}.contains(mask) || !gray.isValid() ||
            !yellow.isValid() || commands.isEmpty() || commands.size() > 2000)
            return false;
        QPainterPath path;
        path.setFillRule(Qt::WindingFill);
        for (const auto &entry : commands) {
            const auto command = entry.toArray();
            const auto op = command.isEmpty() ? QString() : command[0].toString();
            const int count = op == "M" || op == "L" ? 3 : op == "C" ? 7 : op == "Z" ? 1 : 0;
            if (count == 0 || command.size() != count)
                return false;
            for (int i = 1; i < count; ++i)
                if (!command[i].isDouble() || !std::isfinite(command[i].toDouble()) ||
                    std::abs(command[i].toDouble()) > 1000)
                    return false;
            if (op == "M")
                path.moveTo(command[1].toDouble(), command[2].toDouble());
            else if (op == "L")
                path.lineTo(command[1].toDouble(), command[2].toDouble());
            else if (op == "C")
                path.cubicTo(command[1].toDouble(), command[2].toDouble(), command[3].toDouble(),
                             command[4].toDouble(), command[5].toDouble(), command[6].toDouble());
            else
                path.closeSubpath();
        }
        if (path.isEmpty())
            return false;
        vectors.append({path, gray, yellow, unsigned(mask), layer.value("arrow").toBool(),
                        layer.value("back_arrow").toBool(), layer.value("name").toString(),
                        layer.value("motion").toString()});
    }
    for (auto *item : scene()->items())
        item->hide();
    setSceneRect(15, 42, 130, 155);
    scene()->addRect(sceneRect(), Qt::NoPen, QColor("#101b27"));
    for (const auto &vector : vectors) {
        auto *item = scene()->addPath(vector.path, Qt::NoPen, vector.gray);
        item->setData(0, vector.mask);
        item->setData(2, true);
        item->setData(3, vector.name);
        reference_.append({item, vector.gray, vector.yellow, vector.mask, vector.arrow,
                           vector.backArrow, vector.motion});
    }
    setDisplay(display_, axis_);
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    return true;
}

void SeatView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    if (scene3d_)
        scene3d_->setGeometry(viewport()->rect());
}

void SeatView::useSharedScene() {
    delete scene3d_;
    scene3d_ = nullptr;
}
} // namespace attendant

namespace attendant {
bool SeatView::referenceArtworkLoaded() const {
    return !reference_.isEmpty();
}

unsigned SeatView::displayMask() const {
    return display_;
}

SeatAxis SeatView::displayAxis() const {
    return axis_;
}
} // namespace attendant
