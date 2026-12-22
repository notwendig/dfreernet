/**
 * @file ir_document.cpp
 * @brief Ir document operations.
 */
#include "Document.h"
#include "Item.h"
#include "Pronto.h"
#include "internal/ir_document/functions.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QtEndian>
#include <cmath>
#include <functional>
#include <memory>
#include <stdexcept>

/** @brief Project interfaces for iredit. */
namespace iredit {
/** @brief Implementation details for iredit::detail_ir_document. */
namespace detail_ir_document {
[[noreturn]] void fail(const char *message) {
    throw std::runtime_error(QCoreApplication::translate("RNet", message).toStdString());
}

// A bounded NRBF data reader. It never loads .NET types or executes deserialization hooks.
struct Node;
/** @brief Value type used by this interface. */
using Value = std::shared_ptr<Node>;

Value node(Node::Kind kind) {
    auto n = std::make_shared<Node>();
    n->kind = kind;
    return n;
}

} // namespace detail_ir_document

using namespace detail_ir_document;

} // namespace iredit
