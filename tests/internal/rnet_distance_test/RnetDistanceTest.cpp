/**
 * @file RnetDistanceTest.cpp
 * @brief Rnet distance test.
 */
#include "RnetDistanceTest.h"
#include "functions.h"

namespace rnet::qt {
void RnetDistanceTest::decodesTotalAndTripMetres() {
    const auto value = decodeRnetDistanceFrame(CAN_EFF_FLAG | rnetDistanceBroadcastId,
                                               QByteArray::fromHex("3D5B250078030000"));
    QVERIFY(value.valid);
    QCOMPARE(value.totalMetres, quint32(0x255b3d));
    QCOMPARE(value.tripMetres, quint32(888));
}

void RnetDistanceTest::rejectsOtherFrames() {
    const auto payload = QByteArray::fromHex("F2F60500F2F60500");
    QVERIFY(!decodeRnetDistanceFrame(rnetDistanceBroadcastId, payload).valid);
    QVERIFY(!decodeRnetDistanceFrame(CAN_EFF_FLAG | CAN_RTR_FLAG | rnetDistanceBroadcastId, payload)
                 .valid);
    QVERIFY(!decodeRnetDistanceFrame(CAN_EFF_FLAG | 0x1c300205U, payload).valid);
    QVERIFY(
        !decodeRnetDistanceFrame(CAN_EFF_FLAG | rnetDistanceBroadcastId, payload.left(7)).valid);
    QVERIFY(!decodeRnetDistanceFrame(CAN_EFF_FLAG | rnetDistanceBroadcastId,
                                     QByteArray::fromHex("FFFFFFFF00000000"))
                 .valid);
}
} // namespace rnet::qt
