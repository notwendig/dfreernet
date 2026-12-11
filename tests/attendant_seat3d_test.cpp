#include "seat_scene_3d.hpp"
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <QtTest>
using namespace attendant;
class Seat3DTest final:public QObject {
    Q_OBJECT
private slots:
    void platformsShareGeometryAndRemainParallelInThreeDimensions(){
        SeatModel3D model;
        auto *left=model.findChild<Qt3DCore::QEntity *>("leftFootPivot");
        auto *right=model.findChild<Qt3DCore::QEntity *>("rightFootPivot");QVERIFY(left);QVERIFY(right);
        const auto a=left->componentsOfType<Qt3DCore::QTransform>().first(),b=right->componentsOfType<Qt3DCore::QTransform>().first();
        QCOMPARE(a->translation().x(),-b->translation().x());QVERIFY(a->translation().x()>0);
        QCOMPARE(a->translation().y(),b->translation().y());QCOMPARE(a->translation().z(),b->translation().z());
        QCOMPARE(a->rotation(),QQuaternion());QCOMPARE(b->rotation(),QQuaternion());
        const auto vertices=[&](const char *name) {
            auto *part=model.findChild<Qt3DCore::QEntity *>(name);
            auto *mesh=part->componentsOfType<Qt3DRender::QGeometryRenderer>().first();
            return mesh->geometry()->attributes().first()->buffer()->data();
        };
        QCOMPARE(vertices("leftFootplate"),vertices("rightFootplate"));QVERIFY(!vertices("leftFootplate").isEmpty());
        for(auto axis:{SeatAxis::Legrest,SeatAxis::LegLength,SeatAxis::LeftFootplate,SeatAxis::RightFootplate}) {
            model.setDisplay(24,axis);QCOMPARE(a->rotation(),QQuaternion());QCOMPARE(b->rotation(),QQuaternion());
        }
    }
    void selectionHighlightsOnlyTheRequestedPlateAndCorrectMotion(){
        SeatModel3D model;
        const auto entity=[&](const char *name){return model.findChild<Qt3DCore::QEntity *>(name);};
        const auto color=[&](const char *name){return entity(name)->componentsOfType<Qt3DExtras::QPhongMaterial>().first()->diffuse();};
        model.setDisplay(16,SeatAxis::LeftFootplate);
        QCOMPARE(color("leftFootplate"),QColor("#edf431"));QVERIFY(color("rightFootplate")!=QColor("#edf431"));
        QVERIFY(entity("leftFootArrow")->isEnabled());QVERIFY(!entity("rightFootArrow")->isEnabled());
        QVERIFY(!entity("leftLegrestArrow")->isEnabled());QVERIFY(!entity("legLengthArrow")->isEnabled());
        model.setDisplay(24,SeatAxis::Legrest);
        QVERIFY(entity("leftLegrestArrow")->isEnabled());QVERIFY(entity("rightLegrestArrow")->isEnabled());
        QVERIFY(!entity("leftFootArrow")->isEnabled());QVERIFY(!entity("legLengthArrow")->isEnabled());
        QCOMPARE(color("leftLegSupport"),QColor("#edf431"));QCOMPARE(color("leftLegExtension"),QColor("#edf431"));
        model.setDisplay(24,SeatAxis::LegLength);QVERIFY(entity("legLengthArrow")->isEnabled());
        QVERIFY(!entity("leftLegrestArrow")->isEnabled());QVERIFY(!entity("rightLegrestArrow")->isEnabled());
        QVERIFY(!entity("leftFootArrow")->isEnabled());QVERIFY(!entity("rightFootArrow")->isEnabled());
        QVERIFY(color("leftLegSupport")!=QColor("#edf431"));QCOMPARE(color("leftLegExtension"),QColor("#edf431"));
        model.setDisplay(0,SeatAxis::LegLength);QVERIFY(!entity("legLengthArrow")->isEnabled());
    }
};
QTEST_MAIN(Seat3DTest)
#include "attendant_seat3d_test.moc"
