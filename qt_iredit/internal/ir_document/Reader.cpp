/**
 * @file Reader.cpp
 * @brief Bounded nrbf reader that never instantiates .net types or deserialization hooks.
 */
#include "Reader.h"
#include "functions.h"

namespace iredit::detail_ir_document {
quint8 Reader::byte() {
    if (pos_ >= data_.size())
        fail("Truncated IR file.");
    return quint8(data_[pos_++]);
}

int Reader::integer() {
    if (data_.size() - pos_ < 4)
        fail("Truncated IR file.");
    auto n = qFromLittleEndian<qint32>(data_.constData() + pos_);
    pos_ += 4;
    return n;
}

int Reader::length(int n) {
    if (n < 0 || n > maxNodes)
        fail("IR file exceeds supported limits.");
    return n;
}

QString Reader::string() {
    quint32 n = 0;
    int shift = 0;
    for (;;) {
        auto b = byte();
        if (shift >= 28 && (b & 0xf8))
            fail("Invalid IR string length.");
        n |= quint32(b & 127) << shift;
        if (!(b & 128))
            break;
        shift += 7;
    }
    if (n > 65536 || n > quint32(data_.size() - pos_))
        fail("Invalid IR string length.");
    QByteArray bytes = data_.mid(pos_, n);
    pos_ += int(n);
    auto result = QString::fromUtf8(bytes);
    if (result.toUtf8() != bytes)
        fail("Invalid UTF-8 in IR file.");
    return result;
}

TypeInfo Reader::typeInfo(quint8 kind) {
    TypeInfo t;
    t.type = kind;
    switch (kind) {
    case 0:
    case 7:
        t.primitive = byte();
        break;
    case 3:
        t.name = string();
        break;
    case 4:
        t.name = string();
        t.library = integer();
        break;
    case 1:
    case 2:
    case 5:
    case 6:
        break;
    default:
        fail("Unsupported IR field type.");
    }
    return t;
}

Value Reader::primitive(quint8 type) {
    auto n = node(Node::Number);
    if (type == 2 || type == 1)
        n->number = byte();
    else if (type == 8)
        n->number = integer();
    else
        fail("Unsupported IR primitive type.");
    return n;
}

void Reader::add(int id, const Value &v) {
    if (id <= 0 || objects_.contains(id) || objects_.size() >= maxNodes)
        fail("Invalid IR object identifier.");
    objects_.insert(id, v);
}

QVector<Value> Reader::arrayValues(int count) {
    QVector<Value> result;
    result.reserve(count);
    while (result.size() < count) {
        if (pos_ >= data_.size())
            fail("Truncated IR file.");
        auto tag = quint8(data_[pos_]);
        if (tag == 13 || tag == 14) {
            byte();
            int n = tag == 13 ? byte() : integer();
            if (n <= 0 || n > count - result.size())
                fail("Invalid null array in IR file.");
            for (int i = 0; i < n; ++i)
                result.append(node(Node::Null));
        } else
            result.append(record());
    }
    return result;
}

Value Reader::object(int id, const Meta &m) {
    auto n = node(Node::Object);
    n->text = m.name;
    add(id, n);
    for (int i = 0; i < m.names.size(); ++i)
        n->fields.insert(m.names[i],
                         m.types[i].type == 0 ? primitive(m.types[i].primitive) : record());
    return n;
}

Value Reader::record() {
    if (++records_ > maxNodes || ++depth_ > 128)
        fail("IR file exceeds supported limits.");
    auto result = recordBody();
    --depth_;
    return result;
}

Value Reader::recordBody() {
    int tag = byte();
    if (tag == 12) {
        int id = integer();
        auto name = string();
        if (id <= 0 || libraries_.contains(id))
            fail("Invalid IR library identifier.");
        libraries_.insert(id, name);
        return record();
    }
    if (tag == 10)
        return node(Node::Null);
    if (tag == 9) {
        auto n = node(Node::Ref);
        n->number = integer();
        return n;
    }
    if (tag == 6) {
        int id = integer();
        auto n = node(Node::String);
        n->text = string();
        add(id, n);
        return n;
    }
    if (tag == 8)
        return primitive(byte());
    if (tag == 1) {
        int id = integer(), mid = integer();
        if (!meta_.contains(mid))
            fail("Missing IR class metadata.");
        return object(id, meta_.value(mid));
    }
    if (tag == 4 || tag == 5) {
        int id = integer();
        Meta m;
        m.name = string();
        int count = length(integer());
        if (count > 32)
            fail("Unsupported IR class metadata.");
        for (int i = 0; i < count; ++i)
            m.names.append(string());
        QVector<quint8> kinds;
        for (int i = 0; i < count; ++i)
            kinds.append(byte());
        for (auto kind : kinds)
            m.types.append(typeInfo(kind));
        if (tag == 5 && !libraries_.contains(integer()))
            fail("Missing IR library metadata.");
        if (meta_.contains(id))
            fail("Duplicate IR class metadata.");
        if (!(m.name.startsWith(
                  "IRConfigurator.Data.MenuFile`1[[IRConfigurator.Data.ProntoMenuItem,") ||
              m.name == itemClass || m.name.startsWith("System.Collections.Generic.List`1[[")))
            fail("Unsupported class in IR file.");
        meta_.insert(id, m);
        return object(id, m);
    }
    if (tag == 15) {
        int id = integer(), count = integer();
        auto type = byte();
        if (count < 0 || count > 65536)
            fail("IR file exceeds supported limits.");
        if (type != 2 || count > data_.size() - pos_)
            fail("Unsupported IR byte array.");
        auto n = node(Node::Bytes);
        n->bytes = data_.mid(pos_, count);
        pos_ += count;
        add(id, n);
        return n;
    }
    if (tag == 7 || tag == 16 || tag == 17) {
        int id = integer(), count = 0;
        if (tag == 7) {
            if (byte() != 0 || integer() != 1)
                fail("Unsupported multidimensional IR array.");
            count = length(integer());
            auto t = typeInfo(byte());
            if (t.type != 4 && t.type != 2 && t.type != 1)
                fail("Unsupported IR array element type.");
        } else
            count = length(integer());
        auto n = node(Node::Array);
        add(id, n);
        n->values = arrayValues(count);
        return n;
    }
    fail("Unsupported record in IR file.");
}

Reader::Reader(const QByteArray &data) : data_(data) {}

Value Reader::root() {
    if (data_.size() > maxFile)
        fail("IR file exceeds supported limits.");
    if (byte() != 0)
        fail("Not an RnIR3 file.");
    int id = integer();
    integer();
    if (integer() != 1 || integer() != 0)
        fail("Unsupported IR stream version.");
    while (pos_ < data_.size() && quint8(data_[pos_]) != 11)
        record();
    if (byte() != 11 || pos_ != data_.size() || !objects_.contains(id))
        fail("Incomplete IR file.");
    return objects_.value(id);
}

Value Reader::resolve(Value v) const {
    for (int i = 0; v && v->kind == Node::Ref; ++i) {
        if (i > 128 || !objects_.contains(v->number))
            fail("Missing IR object reference.");
        v = objects_.value(v->number);
    }
    if (!v)
        fail("Missing IR value.");
    return v;
}

Value Reader::field(Value v, const QString &name) const {
    v = resolve(v);
    if (v->kind != Node::Object || !v->fields.contains(name))
        fail("Missing IR menu field.");
    return resolve(v->fields.value(name));
}

int Reader::number(Value v) const {
    v = resolve(v);
    if (v->kind != Node::Number)
        fail("Invalid IR numeric field.");
    return v->number;
}

QVector<Value> Reader::list(Value v) const {
    v = resolve(v);
    if (v->kind != Node::Object ||
        !v->text.startsWith(
            "System.Collections.Generic.List`1[[IRConfigurator.Data.ProntoMenuItem,") ||
        v->fields.size() != 3 || !v->fields.contains("_version"))
        fail("Invalid IR menu list.");
    int size = number(field(v, "_size"));
    auto a = field(v, "_items");
    if (a->kind != Node::Array || size < 0 || size > a->values.size())
        fail("Invalid IR menu list.");
    return a->values.mid(0, size);
}

QByteArray Reader::bytes(Value v) const {
    v = resolve(v);
    if (v->kind == Node::Null)
        return {};
    if (v->kind == Node::Bytes)
        return v->bytes;
    if (v->kind != Node::Object ||
        !v->text.startsWith("System.Collections.Generic.List`1[[System.Byte,") ||
        v->fields.size() != 3 || !v->fields.contains("_version"))
        fail("Invalid IR code list.");
    int size = number(field(v, "_size"));
    auto a = field(v, "_items");
    if (a->kind != Node::Bytes || size < 0 || size > a->bytes.size())
        fail("Invalid IR code list.");
    return a->bytes.left(size);
}
} // namespace iredit::detail_ir_document
