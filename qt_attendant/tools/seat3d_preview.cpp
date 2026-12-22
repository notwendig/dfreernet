/**
 * @file seat3d_preview.cpp
 * @brief Seat3d preview operations.
 */
#include "../SeatModel3D.h"
#include "../SeatScene3D.h"
#include <QApplication>
#include <QDir>
#include <QTimer>
#include <Qt3DRender/QRenderCapture>
#include <cstdio>
using namespace attendant;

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
    scene.setWindowTitle("Sitzgrafik · Qt 3D · Offline-Vorschau");
    scene.resize(600, 680);
    scene.show();

    /**
     * @brief Recorded packet identifier, CAN identifier and payload in a capture fixture.
     * @note This aggregate is local to its operation and has no independent interface.
     */
    struct Frame {     /**
                        * @brief Name retained by this instance.
                        */
        QString name;  /**
                        * @brief Mask retained by this instance.
                        */
        unsigned mask; /**
                        * @brief Axis retained by this instance.
                        */
        SeatAxis axis;
    };

    const QList<Frame> frames{{"neutral", 0, SeatAxis::Unknown},
                              {"lift", 36, SeatAxis::Lift},
                              {"backrest", 1, SeatAxis::Backrest},
                              {"tilt", 7, SeatAxis::Tilt},
                              {"legrest", 24, SeatAxis::Legrest},
                              {"leg-length", 24, SeatAxis::LegLength},
                              {"left-footplate", 16, SeatAxis::LeftFootplate},
                              {"right-footplate", 8, SeatAxis::RightFootplate}};
    int index = 0;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, &scene, [&] {
        auto *reply = scene.requestCapture();
        QObject::connect(reply, &Qt3DRender::QRenderCaptureReply::completed, &scene, [&, reply] {
            const auto path = folder + "/" + frames[index].name + ".png";
            if (reply->image().isNull() || !reply->saveImage(path)) {
                std::fprintf(stderr, "3D capture failed\n");
                app.exit(2);
                return;
            }
            std::fprintf(stderr, "Saved %s\n", qPrintable(path));
            reply->deleteLater();
            if (++index == frames.size()) {
                app.quit();
                return;
            }
            scene.setDisplay(frames[index].mask, frames[index].axis);
            timer.start(250);
        });
    });
    scene.setDisplay(frames[0].mask, frames[0].axis);
    timer.start(1200);
    QTimer::singleShot(25000, &app, [&] {
        std::fprintf(stderr, "3D render timed out\n");
        app.exit(3);
    });
    return app.exec();
}
