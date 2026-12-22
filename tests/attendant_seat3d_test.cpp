/**
 * @file attendant_seat3d_test.cpp
 * @brief Attendant seat3d test operations.
 */
#include "../qt_attendant/SeatModel3D.h"
#include "../qt_attendant/SeatScene3D.h"
#include "internal/attendant_seat3d_test/functions.h"
#include <QCryptographicHash>
#include <QFile>
#include <QSet>
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QConeMesh>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DRender/QGeometryRenderer>
#include <QtTest>
#include <cmath>
#include <cstring>
using namespace attendant;

QTEST_MAIN(Seat3DTest)
