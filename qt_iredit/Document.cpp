/**
 * @file Document.cpp
 * @brief Ir menu document with its ordered command entries.
 */
#include "Document.h"
#include "internal/ir_document/functions.h"

namespace iredit {
void Document::validate() const {
    if (items.size() > 255 || shortcuts.size() != 8)
        fail("Invalid IR menu size or shortcut table.");
    for (int i = 0; i < items.size(); ++i) {
        const auto &item = items[i];
        if (item.name.trimmed().isEmpty() || item.name.size() > 256)
            fail("Enter a non-empty name of at most 256 characters.");
        if (item.parent > i ||
            (item.parent && !(items[item.parent - 1].folder() || items[item.parent - 1].macro())))
            fail("Invalid parent reference in IR menu.");
        if (item.codes[0].size() > 65536 || item.codes[1].size() > 65536)
            fail("IR code exceeds the supported size.");
    }
    for (char c : shortcuts)
        if (quint8(c) != 255 && quint8(c) >= items.size())
            fail("Invalid shortcut reference in IR menu.");
}
} // namespace iredit

namespace iredit {
void Document::setCode(int index, int slot, const QByteArray &code) {
    if (index < 0 || index >= items.size() || slot < 0 || slot > 1 || items[index].folder() ||
        items[index].macro())
        fail("Select an IR command first.");
    items[index].codes[slot] = code;
    if (items[index].codes[0].isEmpty() && items[index].codes[1].isEmpty())
        items[index].flags &= ~quint8(0x28);
    else
        items[index].flags = (items[index].flags & ~quint8(0x08)) | 0x20;
}
} // namespace iredit

namespace iredit {
int Document::addFolder(const QString &name, int parent) {
    if (items.size() >= 255 || parent >= items.size() || parent < -1 ||
        (parent >= 0 && !items[parent].folder()))
        fail("Cannot add an IR device here.");
    Item i;
    i.name = name;
    i.flags = 0x40;
    i.parent = quint8(parent + 1);
    items.append(i);
    return items.size() - 1;
}
} // namespace iredit

namespace iredit {
int Document::addCommand(const QString &name, int parent) {
    if (items.size() >= 255 || parent < 0 || parent >= items.size() || !items[parent].folder())
        fail("Select a device or folder first.");
    Item i;
    i.name = name;
    i.parent = quint8(parent + 1);
    items.append(i);
    return items.size() - 1;
}
} // namespace iredit

namespace iredit {
void Document::remove(int index) {
    validate();
    if (index < 0 || index >= items.size())
        fail("Select an IR menu entry first.");
    QVector<bool> removed(items.size(), false);
    QVector<int> map(items.size(), -1);
    for (int i = 0; i < items.size(); ++i)
        removed[i] = i == index || (items[i].parent && removed[items[i].parent - 1]);
    QVector<Item> remaining;
    for (int i = 0; i < items.size(); ++i)
        if (!removed[i]) {
            map[i] = remaining.size();
            remaining.append(items[i]);
        }
    for (auto &i : remaining)
        if (i.parent)
            i.parent = quint8(map[i.parent - 1] + 1);
    for (char &c : shortcuts)
        if (quint8(c) != 255)
            c = map[quint8(c)] < 0 ? char(255) : char(map[quint8(c)]);
    items = remaining;
    validate();
}
} // namespace iredit

namespace iredit {
QByteArray Document::rnir3() const {
    validate();
    return Writer().write(*this);
}
} // namespace iredit

namespace iredit {
Document Document::fromRnir3(const QByteArray &data) {
    Reader r(data);
    auto root = r.root();
    if (root->kind != Node::Object ||
        !root->text.startsWith(
            "IRConfigurator.Data.MenuFile`1[[IRConfigurator.Data.ProntoMenuItem,"))
        fail("Not a supported Pronto RnIR3 menu.");
    if (r.number(r.field(root, "Version")) != 4)
        fail("Only RnIR3 version 4 menus are supported.");
    if (root->fields.size() != 3)
        fail("Unsupported extra IR menu fields.");
    Document d;
    d.shortcuts = r.bytes(r.field(root, "ShortcutIndex"));
    for (auto value : r.list(r.field(root, "MenuList"))) {
        value = r.resolve(value);
        if (value->kind != Node::Object || value->text != itemClass || value->fields.size() != 6)
            fail("Unsupported IR menu item.");
        auto byteField = [&](const char *field) {
            int n = r.number(r.field(value, field));
            if (n < 0 || n > 255)
                fail("Invalid IR numeric field.");
            return quint8(n);
        };
        Item i;
        i.flags = byteField("Flags");
        i.parent = byteField("Parent");
        i.textIndex = byteField("TextIndex");
        auto name = r.field(value, "Name");
        if (name->kind != Node::String)
            fail("Invalid IR item name.");
        i.name = name->text;
        i.codes[0] = r.bytes(r.field(value, "IRCode0"));
        i.codes[1] = r.bytes(r.field(value, "IRCode1"));
        d.items.append(i);
    }
    d.validate();
    return d;
}
} // namespace iredit

namespace iredit {
QByteArray Document::json() const {
    validate();
    QJsonArray entries;
    for (const auto &i : items)
        entries.append(QJsonObject{{"name", i.name},
                                   {"flags", i.flags},
                                   {"parent", i.parent},
                                   {"textIndex", i.textIndex},
                                   {"code0", QString::fromLatin1(i.codes[0].toHex())},
                                   {"code1", QString::fromLatin1(i.codes[1].toHex())}});
    return QJsonDocument(QJsonObject{{"format", "qt_iredit"},
                                     {"version", 1},
                                     {"shortcuts", QString::fromLatin1(shortcuts.toHex())},
                                     {"items", entries}})
        .toJson();
}
} // namespace iredit

namespace iredit {
Document Document::fromJson(const QByteArray &data) {
    QJsonParseError error;
    auto json = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !json.isObject())
        fail("Invalid IR project JSON.");
    auto root = json.object();
    if (root["format"] != "qt_iredit" || root["version"].toInt(-1) != 1 || !root["items"].isArray())
        fail("Unsupported IR project format.");
    auto bytes = [](const QJsonValue &v) {
        auto s = v.toString();
        if (!v.isString() || s.size() % 2 ||
            !QRegularExpression("^[0-9a-fA-F]*$").match(s).hasMatch())
            fail("Invalid hexadecimal code in IR project.");
        return QByteArray::fromHex(s.toLatin1());
    };
    Document d;
    d.shortcuts = bytes(root["shortcuts"]);
    for (const auto &v : root["items"].toArray()) {
        if (!v.isObject())
            fail("Invalid IR project entry.");
        auto o = v.toObject();
        Item i;
        i.name = o["name"].toString();
        auto number = [&](const char *key) {
            int n = o[key].toInt(-1);
            if (n < 0 || n > 255 || o[key].toDouble(-1) != n)
                fail("Invalid IR project entry.");
            return quint8(n);
        };
        i.flags = number("flags");
        i.parent = number("parent");
        i.textIndex = number("textIndex");
        i.codes[0] = bytes(o["code0"]);
        i.codes[1] = bytes(o["code1"]);
        d.items.append(i);
    }
    d.validate();
    return d;
}
} // namespace iredit

namespace iredit {
Document Document::load(const QString &file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        throw std::runtime_error(f.errorString().toStdString());
    if (f.size() > maxFile)
        fail("IR file exceeds supported limits.");
    auto data = f.readAll();
    return data.trimmed().startsWith('{') ? fromJson(data) : fromRnir3(data);
}
} // namespace iredit

namespace iredit {
void Document::save(const QString &file) const {
    auto bytes =
        QFileInfo(file).suffix().compare("RnIR3", Qt::CaseInsensitive) == 0 ? rnir3() : json();
    if (bytes.size() > maxFile)
        fail("IR file exceeds supported limits.");
    QSaveFile out(file);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
        throw std::runtime_error(out.errorString().toStdString());
}
} // namespace iredit
