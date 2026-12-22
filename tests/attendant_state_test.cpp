/**
 * @file attendant_state_test.cpp
 * @brief Attendant state test operations.
 */
#include "../qt_attendant/AttendantController.h"
#include "../qt_attendant/AttendantState.h"
#include "../qt_attendant/CanControl.h"
#include "../qt_attendant/CapturePlayback.h"
#include "../qt_attendant/Input.h"
#include "../qt_attendant/ModuleEnrollment.h"
#include "../qt_attendant/StartupConfig.h"
#include "../qt_attendant/State.h"
#include "../qt_attendant/attendant_state.h"
#include "../qt_attendant/capture_playback.h"
#include "internal/attendant_state_test/functions.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>

#include <QJsonDocument>
#include <QtTest>
#include <cstring>
#include <limits>
#if defined(Q_OS_LINUX)
#include <linux/can.h>
#endif
#include <cmath>
using namespace attendant;

QTEST_GUILESS_MAIN(AttendantTest)
