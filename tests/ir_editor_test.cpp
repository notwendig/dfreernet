/**
 * @file ir_editor_test.cpp
 * @brief Ir editor test operations.
 */
#include "../qt_iredit/Document.h"
#include "../qt_iredit/EditorWindow.h"
#include "../qt_iredit/Item.h"
#include "../qt_iredit/Pronto.h"
#include "internal/ir_editor_test/functions.h"
#include <QAction>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
using namespace iredit;

/** @brief Implementation details for detail_ir_editor_test. */
namespace detail_ir_editor_test {
QString example() {
    // Synthetic 32-bit pulse-distance signal; not a bundled manufacturer's code.
    QStringList w = {"0000", "006F", "0000", "0022", "0151", "00A7"};
    for (int i = 0; i < 32; ++i)
        w << "0015" << (i % 2 ? "003F" : "0015");
    return w.join(' ') + " 0016 05D5";
}

Document sample() {
    Document d;
    int device = d.addFolder("Device");
    int cmd = d.addCommand("Input 1", device);
    d.setCode(cmd, 0, Pronto::parse(example()).toRnet());
    d.items[cmd].flags |= 0x08;
    int other = d.addFolder("Second");
    int nested = d.addFolder("Folder", other);
    int alt = d.addCommand("Other", nested);
    d.setCode(alt, 1, QByteArray::fromHex("01020304"));
    d.shortcuts[0] = char(alt);
    return d;
}

void same(const Document &a, const Document &b) {
    QCOMPARE(a.items.size(), b.items.size());
    QCOMPARE(a.shortcuts, b.shortcuts);
    for (int i = 0; i < a.items.size(); ++i) {
        QCOMPARE(a.items[i].name, b.items[i].name);
        QCOMPARE(a.items[i].flags, b.items[i].flags);
        QCOMPARE(a.items[i].parent, b.items[i].parent);
        QCOMPARE(a.items[i].textIndex, b.items[i].textIndex);
        for (int slot = 0; slot < 2; ++slot)
            QCOMPARE(a.items[i].codes[slot], b.items[i].codes[slot]);
    }
}
} // namespace detail_ir_editor_test

using namespace detail_ir_editor_test;

QTEST_MAIN(IrEditorTest)
