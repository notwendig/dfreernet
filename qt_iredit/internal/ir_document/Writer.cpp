/**
 * @file Writer.cpp
 * @brief Writer.
 */
#include "Writer.h"
#include "functions.h"

namespace iredit::detail_ir_document {
void Writer::byte(int b) {
    data_.append(char(b));
}

void Writer::integer(int n) {
    auto v = qToLittleEndian<qint32>(n);
    data_.append(reinterpret_cast<const char *>(&v), 4);
}

void Writer::string(const QString &s) {
    auto utf8 = s.toUtf8();
    quint32 n = utf8.size();
    while (n >= 128) {
        byte((n & 127) | 128);
        n >>= 7;
    }
    byte(n);
    data_.append(utf8);
}

void Writer::reference(std::function<void(int)> write) {
    int id = next_++;
    byte(9);
    integer(id);
    pending_.append([write = std::move(write), id] { write(id); });
}

void Writer::typeInfo(const TypeInfo &t) {
    if (t.type == 0 || t.type == 7)
        byte(t.primitive);
    else if (t.type == 3)
        string(t.name);
    else if (t.type == 4) {
        string(t.name);
        integer(2);
    }
}

void Writer::klass(int id, const QString &name, const QStringList &names,
                   const QVector<TypeInfo> &types, bool system) {
    byte(system ? 4 : 5);
    integer(id);
    string(name);
    integer(names.size());
    for (const auto &n : names)
        string(n);
    for (const auto &t : types)
        byte(t.type);
    for (const auto &t : types)
        typeInfo(t);
    if (!system)
        integer(2);
}

void Writer::byteList(int id, const QByteArray &b) {
    klass(id, byteListClass, {"_items", "_size", "_version"},
          {{7, 2, {}, 0}, {0, 8, {}, 0}, {0, 8, {}, 0}}, true);
    reference([this, b](int arrayId) {
        byte(15);
        integer(arrayId);
        integer(b.size());
        byte(2);
        data_.append(b);
    });
    integer(b.size());
    integer(0);
}

void Writer::item(int id, const Item &i) {
    klass(id, itemClass, {"Flags", "Parent", "TextIndex", "Name", "IRCode0", "IRCode1"},
          {{0, 2, {}, 0},
           {0, 2, {}, 0},
           {0, 2, {}, 0},
           {1, 0, {}, 0},
           {3, 0, byteListClass, 0},
           {3, 0, byteListClass, 0}});
    byte(i.flags);
    byte(i.parent);
    byte(i.textIndex);
    byte(6);
    integer(next_++);
    string(i.name);
    reference([this, b = i.codes[0]](int listId) { byteList(listId, b); });
    reference([this, b = i.codes[1]](int listId) { byteList(listId, b); });
}

QByteArray Writer::write(const Document &d) {
    byte(0);
    integer(1);
    integer(-1);
    integer(1);
    integer(0);
    byte(12);
    integer(2);
    string(assembly);
    klass(1, menuClass, {"Version", "MenuList", "ShortcutIndex"},
          {{0, 2, {}, 0}, {3, 0, itemListClass, 0}, {3, 0, byteListClass, 0}});
    byte(4);
    // Use deferred object references, matching BinaryFormatter's dependency
    // ordering. MenuFile's deserialization constructor accesses its lists.
    reference([this, items = d.items](int listId) {
        klass(listId, itemListClass, {"_items", "_size", "_version"},
              {{4, 0, itemClass + "[]", 2}, {0, 8, {}, 0}, {0, 8, {}, 0}}, true);
        reference([this, items](int arrayId) {
            byte(7);
            integer(arrayId);
            byte(0);
            integer(1);
            integer(items.size());
            byte(4);
            string(itemClass);
            integer(2);
            for (const auto &i : items)
                reference([this, i](int itemId) { item(itemId, i); });
        });
        integer(items.size());
        integer(0);
    });
    reference([this, b = d.shortcuts](int listId) { byteList(listId, b); });
    for (int i = 0; i < pending_.size(); ++i) {
        auto write = pending_[i];
        write();
    }
    byte(11);
    return data_;
}
} // namespace iredit::detail_ir_document
