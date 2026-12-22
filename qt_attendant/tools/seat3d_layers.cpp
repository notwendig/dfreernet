/**
 * @file seat3d_layers.cpp
 * @brief Seat3d layers operations.
 */
#include "../SeatModel3D.h"
#include "../SeatScene3D.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DRender/QClearBuffers>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QRenderCapture>
#include <Qt3DRender/QRenderSurfaceSelector>
#include <Qt3DRender/QRenderTarget>
#include <Qt3DRender/QRenderTargetOutput>
#include <Qt3DRender/QRenderTargetSelector>
#include <Qt3DRender/QTexture>
#include <Qt3DRender/QViewport>
#include <cstdio>

using namespace attendant;
using Qt3DCore::QEntity;

/**
 * @brief Runs this command-line tool or application event loop.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument vector; entries remain owned by the caller.
 * @return Exit status: zero on success, nonzero on failure.
 */
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (argc != 2)
        return 2;
    const QString folder = QString::fromLocal8Bit(argv[1]);
    QDir().mkpath(folder);
    SeatScene3D scene;
    scene.setWindowTitle("Sitzelemente exportieren · Offline · kein CAN");
    scene.resize(600, 680);
    Qt3DExtras::Qt3DWindow *window = nullptr;
    for (auto *candidate : QGuiApplication::allWindows())
        if (auto *view = qobject_cast<Qt3DExtras::Qt3DWindow *>(candidate))
            window = view;
    if (!window)
        return 3;
    auto *surface = qobject_cast<Qt3DRender::QRenderSurfaceSelector *>(window->activeFrameGraph());
    auto *viewport = surface->findChild<Qt3DRender::QViewport *>();
    auto *clear = surface->findChild<Qt3DRender::QClearBuffers *>();
    auto *targetNode = new Qt3DRender::QRenderTargetSelector(viewport);
    auto *target = new Qt3DRender::QRenderTarget(targetNode);
    const QSize size(2400, 2720);
    for (bool depth : {false, true}) {
        auto *texture = new Qt3DRender::QTexture2D(target);
        texture->setSize(size.width(), size.height());
        texture->setGenerateMipMaps(false);
        texture->setFormat(depth ? Qt3DRender::QAbstractTexture::D24
                                 : Qt3DRender::QAbstractTexture::RGBA8_UNorm);
        auto *output = new Qt3DRender::QRenderTargetOutput(target);
        output->setAttachmentPoint(depth ? Qt3DRender::QRenderTargetOutput::Depth
                                         : Qt3DRender::QRenderTargetOutput::Color0);
        output->setTexture(texture);
        target->addOutput(output);
    }
    targetNode->setTarget(target);
    clear->setParent(targetNode);
    clear->setClearColor(Qt::transparent);
    surface->setExternalRenderTargetSize(size);
    scene.show();
    auto *model = scene.model();
    QList<QEntity *> meshes, arrows;
    for (auto *entity : model->findChildren<QEntity *>()) {
        if (entity->objectName().endsWith("Arrow"))
            arrows.append(entity);
        if (!entity->componentsOfType<Qt3DRender::QGeometryRenderer>().isEmpty())
            meshes.append(entity);
    }
    const auto arrowRoot = [&](QEntity *mesh) -> QEntity * {
        for (auto *parent = mesh->parent(); parent && parent != model; parent = parent->parent())
            if (auto *entity = qobject_cast<QEntity *>(parent);
                entity && entity->objectName().endsWith("Arrow"))
                return entity;
        return nullptr;
    };

    /**
     * @brief Local aggregate holding task.
     * @note This aggregate is local to its operation and has no independent interface.
     */
    struct Task { /**
                   * @brief File retained by this instance.
                   */
        QString file, name /**< @brief Name value or retained state. */,
            variant /**< @brief Variant value or retained state. */; /**
                                                                      * @brief Body retained by this
                                                                      * instance.
                                                                      */
        QEntity *body = nullptr, *arrow /**< @brief Arrow value or retained state. */ =
                                     nullptr; /**
                                               * @brief Sign retained by this instance.
                                               */
        int sign = 0;
    };

    QList<Task> tasks{{"reference.png", "reference", "gray"}};
    int sequence = 0;
    for (auto *entity : meshes) {
        if (arrowRoot(entity))
            continue;
        QString name = entity->objectName();
        if (name == "seatSeam" || name == "backrestSeam") {
            const auto pose = entity->componentsOfType<Qt3DCore::QTransform>().first();
            name += pose->translation().x() > 0 ? "Left" : "Right";
        }
        for (const auto &variant : {QString("gray"), QString("gold")})
            tasks.append(
                {QString("%1-%2-%3.png").arg(++sequence, 2, 10, QChar('0')).arg(name, variant),
                 name, variant, entity});
    }
    for (auto *entity : arrows)
        for (int sign : {-1, 1})
            tasks.append({QString("%1-%2-%3.png")
                              .arg(++sequence, 2, 10, QChar('0'))
                              .arg(entity->objectName(), sign > 0 ? "positive" : "negative"),
                          entity->objectName(), "arrow", nullptr, entity, sign});
    int index = 0;
    QJsonArray manifest;
    const auto prepare = [&] {
        const auto &task = tasks[index];
        model->setDisplay(task.variant == "gold" ? 63 : 0,
                          task.variant == "gold" ? SeatAxis::Legrest : SeatAxis::Unknown);
        for (auto *entity : arrows)
            entity->setEnabled(false);
        for (auto *mesh : meshes)
            mesh->setEnabled(index == 0 && !arrowRoot(mesh));
        if (task.body)
            task.body->setEnabled(true);
        if (task.arrow) {
            task.arrow->setEnabled(true);
            for (auto *child :
                 task.arrow->findChildren<QEntity *>(QString(), Qt::FindDirectChildrenOnly)) {
                const auto poses = child->componentsOfType<Qt3DCore::QTransform>();
                child->setEnabled(!poses.isEmpty() &&
                                  (poses.first()->translation().y() > 0 ? 1 : -1) == task.sign);
            }
        }
    };
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, &scene, [&] {
        auto *reply = scene.requestCapture();
        QObject::connect(reply, &Qt3DRender::QRenderCaptureReply::completed, &scene, [&, reply] {
            const auto image = reply->image();
            const auto &task = tasks[index];
            if (image.size() != size || image.pixelColor(0, 0).alpha() != 0 ||
                !image.save(folder + "/" + task.file)) {
                std::fprintf(stderr, "Transparent capture failed: %dx%d alpha=%d\n", image.width(),
                             image.height(), image.pixelColor(0, 0).alpha());
                app.exit(4);
                return;
            }
            manifest.append(QJsonObject{{"file", task.file},
                                        {"name", task.name},
                                        {"variant", task.variant},
                                        {"direction", task.sign}});
            std::fprintf(stderr, "Layer %d/%lld: %s\n", index + 1,
                         static_cast<long long>(tasks.size()), qPrintable(task.file));
            reply->deleteLater();
            if (++index == tasks.size()) {
                QFile file(folder + "/manifest.json");
                if (!file.open(QIODevice::WriteOnly)) {
                    app.exit(5);
                    return;
                }
                file.write(QJsonDocument(QJsonObject{{"width", size.width()},
                                                     {"height", size.height()},
                                                     {"layers", manifest}})
                               .toJson());
                app.quit();
                return;
            }
            prepare();
            timer.start(100);
        });
    });
    prepare();
    timer.start(1200);
    QTimer::singleShot(180000, &app, [&] {
        std::fprintf(stderr, "Layer rendering timed out\n");
        app.exit(6);
    });
    return app.exec();
}
