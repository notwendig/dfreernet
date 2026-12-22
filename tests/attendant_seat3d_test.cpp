#include "seat_scene_3d.hpp"
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <QtTest>
#include <QCryptographicHash>
#include <QFile>
#include <QSet>
#include <cstring>
#include <cmath>
using namespace attendant;
class Seat3DTest final:public QObject {
    Q_OBJECT
private slots:
    void bracesAreCloserAndLegrestsUseOneCenteredDoubleEndedArrow(){
        SeatModel3D model;
        const auto entity=[&](const QString &name){return model.findChild<Qt3DCore::QEntity *>(name);};
        const auto position=[&](const QString &name){return entity(name)->componentsOfType<Qt3DCore::QTransform>().first()->translation();};
        QCOMPARE(position("leftLegSupport").x(),.28f);QCOMPARE(position("rightLegSupport").x(),-.28f);
        QCOMPARE(position("leftLegExtension").x(),.28f);QCOMPARE(position("rightLegExtension").x(),-.28f);
        QCOMPARE(position("leftFootPivot").x(),.43f);QCOMPARE(position("rightFootPivot").x(),-.43f);
        auto *arc=entity("legrestArrow");QVERIFY(arc);QVERIFY(!arc->property("singleDirection").toBool());
        QCOMPARE(arc->property("startDegrees").toFloat(),-90.f);QCOMPARE(arc->property("endDegrees").toFloat(),180.f);
        QVERIFY(qAbs(arc->property("arcRadius").toFloat()-.55f)<.00001f);
        QVERIFY(arc->findChild<Qt3DCore::QEntity *>("curvedTipPositive"));
        QVERIFY(arc->findChild<Qt3DCore::QEntity *>("curvedTipNegative"));
        QCOMPARE(position("legrestArrow").x(),0.f);
        QCOMPARE(arc->property("rotationDirection").toString(),QString("bidirectional"));
        QCOMPARE(arc->property("sweepDegrees").toFloat(),-90.f);
        QCOMPARE(arc->property("arcSpanDegrees").toFloat(),90.f);
        const auto rotation=arc->componentsOfType<Qt3DCore::QTransform>().first()->rotation();
        const auto verifyTip=[&](const QString &name,const QVector3D &expectedDirection,const QVector3D &expectedApex){
            const auto tip=arc->findChild<Qt3DCore::QEntity *>(name);
            const auto pose=tip->componentsOfType<Qt3DCore::QTransform>().first();
            const auto direction=rotation.rotatedVector(pose->rotation().rotatedVector({0,1,0}));
            const auto apex=rotation.rotatedVector(pose->translation())+direction*arc->property("headLength").toFloat()/2;
            QVERIFY((direction-expectedDirection).length()<.00001f);
            QVERIFY((apex-expectedApex).length()<.00001f);
        };
        verifyTip("curvedTipPositive",{0,1,0},{0,0,.55f});
        verifyTip("curvedTipNegative",{0,0,-1},{0,-.55f,0});
        QVERIFY(qAbs(position("legrestArrow").y()-1.53f)<.00001f);
        QCOMPARE(position("legrestArrow").z(),.7f);
    }
    void allArrowsAreRedAndUseLiftThicknessAndBackArcUsesItsLowerAxis(){
        SeatModel3D model;
        const auto lift=model.findChild<Qt3DCore::QEntity *>("liftArrow");
        const auto radius=lift->findChild<Qt3DExtras::QCylinderMesh *>()->radius();
        const auto tipGeometry=[](Qt3DCore::QEntity *tip) {
            return tip->componentsOfType<Qt3DRender::QGeometryRenderer>().first()
                ->geometry()->attributes().first()->buffer()->data();
        };
        const auto reference=tipGeometry(lift->findChild<Qt3DCore::QEntity *>("straightTipPositive"));
        QCOMPARE(reference.size(),24*6*int(sizeof(float))); // Eight triangles form the flat prism.
        int arrows=0,tips=0;
        for(auto *entity:model.findChildren<Qt3DCore::QEntity *>()) {
            if(!entity->objectName().endsWith("Arrow"))continue;
            ++arrows;
            for(auto *shaft:entity->findChildren<Qt3DExtras::QCylinderMesh *>())QCOMPARE(shaft->radius(),radius);
            for(auto *tip:entity->findChildren<Qt3DCore::QEntity *>()) {
                if(!tip->objectName().contains("Tip"))continue;
                QCOMPARE(tipGeometry(tip),reference);
                ++tips;
            }
            for(auto *material:entity->findChildren<Qt3DExtras::QPhongMaterial *>())QCOMPARE(material->diffuse(),QColor("#e60808"));
        }
        QCOMPARE(arrows,7);
        QCOMPARE(tips,14);
        auto *back=model.findChild<Qt3DCore::QEntity *>("reclineArrow");
        QVERIFY(back->property("curved").toBool());
        QCOMPARE(back->property("arcSpanDegrees").toFloat(),110.f);
        QCOMPARE(back->property("middleDegrees").toFloat(),55.f);
        const auto axis=back->componentsOfType<Qt3DCore::QTransform>().first()->translation();
        QVERIFY(qAbs(axis.x()-1.f)<.00001f);QVERIFY(qAbs(axis.y()-1.9395f)<.001f);QVERIFY(qAbs(axis.z()+.8136f)<.001f);
        QCOMPARE(back->property("arcRadius").toFloat(),.85f);
        const auto rotation=back->componentsOfType<Qt3DCore::QTransform>().first()->rotation();
        const auto zero=rotation.rotatedVector(QVector3D(0,0,1)),ninety=rotation.rotatedVector(QVector3D(0,1,0));
        QVERIFY(zero.z()<-.99f);QVERIFY(qAbs(zero.y())<.00001f);
        QVERIFY(ninety.y()>.99f);QVERIFY(qAbs(ninety.z())<.00001f);
    }
    void tiltIsCenteredAndFootplateArcsFoldBackwards(){
        SeatModel3D model;
        const auto entity=[&](const QString &name){return model.findChild<Qt3DCore::QEntity *>(name);};
        const auto position=[&](const QString &name){return entity(name)->componentsOfType<Qt3DCore::QTransform>().first()->translation();};
        const auto seat=position("seat"),tilt=position("tiltArrow");
        QCOMPARE(tilt.x(),seat.x());QCOMPARE(tilt.z(),seat.z()+entity("seat")->property("rearEdge").toFloat());QVERIFY(tilt.y()>seat.y()+.13f);
        QVERIFY(entity("tiltArrow")->property("curved").toBool());
        QCOMPARE(entity("tiltArrow")->property("arcSpanDegrees").toFloat(),90.f);
        for(const auto &side:{QString("left"),QString("right")}) {
            auto *arc=entity(side+"FootArrow");QVERIFY(arc->property("curved").toBool());
            const auto hinge=position(side+"FootPivot"),centre=position(side+"FootArrow");
            QCOMPARE(centre.x(),hinge.x());QVERIFY(centre.y()>hinge.y());
            const auto radius=arc->property("arcRadius").toFloat();
            QVERIFY(qAbs(centre.z()+radius-(hinge.z()+position(side+"Footplate").z()+entity(side+"Footplate")->property("frontEdge").toFloat()))<.00001f);
            const auto direction=arc->findChild<Qt3DCore::QEntity *>("curvedTipPositive")->property("motionDirection").value<QVector3D>();
            QVERIFY(direction.z()<-.99f);QVERIFY(qAbs(direction.y())<.00001f);
            QCOMPARE(arc->property("arcSpanDegrees").toFloat(),90.f);
            QCOMPARE(centre.z(),hinge.z()+position(side+"Footplate").z()+entity(side+"Footplate")->property("rearEdge").toFloat());
        }
    }
    void liftAndLegLengthArrowsAreCenteredOnTheirSurfaces(){
        SeatModel3D model;
        const auto position=[&](const char *name){
            return model.findChild<Qt3DCore::QEntity *>(name)->componentsOfType<Qt3DCore::QTransform>().first()->translation();
        };
        const auto seat=position("seat"),lift=position("liftArrow"),length=position("legLengthArrow");
        QCOMPARE(lift.x(),seat.x());QCOMPARE(lift.z(),seat.z());
        QVERIFY(lift.y()-.7f*1.18f*.6f>seat.y()+.13f);
        QCOMPARE(length.x(),(position("leftFootPivot").x()+position("rightFootPivot").x())/2);
        QVERIFY(length.y()>position("leftFootPivot").y());
    }
    void geometryComesFromTheEditableFreeCadFileAndHasValidSurfaceNormals(){
        SeatModel3D model;
        QCOMPARE(model.property("cadBodyCount").toInt(),15);
        QCOMPARE(model.property("geometrySource").toString(),QString("cad/bgm-seat/output/BGM-Sitz.FCStd"));
        QFile source(QFINDTESTDATA("../cad/bgm-seat/output/BGM-Sitz.FCStd"));
        QVERIFY(source.open(QIODevice::ReadOnly));
        QCOMPARE(model.property("geometrySourceSha256").toString(),
                 QString::fromLatin1(QCryptographicHash::hash(source.readAll(),QCryptographicHash::Sha256).toHex()));
        QSet<QString> bodies;int triangles=0;
        for(auto *part:model.findChildren<Qt3DCore::QEntity *>()) {
            const auto body=part->property("cadBody").toString();if(body.isEmpty())continue;
            QVERIFY(!bodies.contains(body));bodies.insert(body);
            const auto mesh=part->componentsOfType<Qt3DRender::QGeometryRenderer>().first();
            const auto bytes=mesh->geometry()->attributes().first()->buffer()->data();
            QVERIFY(!bytes.isEmpty());QCOMPARE(bytes.size()%(18*qsizetype(sizeof(float))),0);
            triangles+=bytes.size()/(18*sizeof(float));
            for(qsizetype offset=0;offset<bytes.size();offset+=18*sizeof(float)) {
                float points[18];std::memcpy(points,bytes.constData()+offset,sizeof(points));
                for(float value:points)QVERIFY(std::isfinite(value));
                const QVector3D a(points[0],points[1],points[2]),b(points[6],points[7],points[8]),c(points[12],points[13],points[14]);
                const QVector3D normal(points[3],points[4],points[5]);
                QVERIFY(qAbs(normal.length()-1)<0.00001f);
                QVERIFY(QVector3D::dotProduct(QVector3D::crossProduct(b-a,c-a),normal)>-0.0000001f);
            }
        }
        QCOMPARE(bodies.size(),15);QVERIFY(bodies.contains("BackCushion"));
        QVERIFY(bodies.contains("LeftFootplate"));QVERIFY(bodies.contains("RightFootplate"));
        QVERIFY(triangles>1000);QVERIFY(triangles<30000);
    }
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
        QVERIFY(!entity("legrestArrow")->isEnabled());QVERIFY(!entity("legLengthArrow")->isEnabled());
        model.setDisplay(24,SeatAxis::Legrest);
        QVERIFY(entity("legrestArrow")->isEnabled());
        auto *down=entity("legrestDownArrowHalf");
        QVERIFY(down);
        QVERIFY(down->isEnabled());
        model.setDisplay(24,SeatAxis::Legrest,false);
        QVERIFY(!down->isEnabled());
        QVERIFY(entity("legrestArrow")->isEnabled());
        QVERIFY(entity("curvedTipPositive")->isEnabled());
        model.setDisplay(24,SeatAxis::Legrest,true);
        QVERIFY(down->isEnabled());
        QVERIFY(!entity("leftFootArrow")->isEnabled());QVERIFY(!entity("legLengthArrow")->isEnabled());
        QCOMPARE(color("leftLegSupport"),QColor("#edf431"));QCOMPARE(color("leftLegExtension"),QColor("#edf431"));
        model.setDisplay(24,SeatAxis::LegLength);QVERIFY(entity("legLengthArrow")->isEnabled());
        QVERIFY(!entity("legrestArrow")->isEnabled());
        QVERIFY(!entity("leftFootArrow")->isEnabled());QVERIFY(!entity("rightFootArrow")->isEnabled());
        QVERIFY(color("leftLegSupport")!=QColor("#edf431"));QCOMPARE(color("leftLegExtension"),QColor("#edf431"));
        model.setDisplay(0,SeatAxis::LegLength);QVERIFY(!entity("legLengthArrow")->isEnabled());
    }
};
QTEST_MAIN(Seat3DTest)
#include "attendant_seat3d_test.moc"
