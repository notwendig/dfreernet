/**
 * @file attendant_widgets_test.cpp
 * @brief Attendant widgets test operations.
 */
#include "../qt_attendant/AttendantController.h"
#include "../qt_attendant/AttendantWindow.h"
#include "../qt_attendant/BatteryGauge.h"
#include "../qt_attendant/CjsmSoftkey.h"
#include "../qt_attendant/HotkeyLabel.h"
#include "../qt_attendant/JoystickView.h"
#include "../qt_attendant/PlaybackWindow.h"
#include "../qt_attendant/SeatModel3D.h"
#include "../qt_attendant/SeatPanel.h"
#include "../qt_attendant/SeatScene3D.h"
#include "../qt_attendant/SeatView.h"
#include "../qt_attendant/hotkey_hint.h"
#include "internal/attendant_widgets_test/functions.h"
#include <QAbstractGraphicsShapeItem>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSlider>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTouchEvent>
#include <QTranslator>
#include <QtTest>
#include <cmath>
#include <memory>

using namespace attendant;

QTEST_MAIN(WidgetsTest)
