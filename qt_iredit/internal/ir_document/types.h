/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../Document.h"
#include "../../Item.h"
#include "../../Pronto.h"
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

namespace iredit::detail_ir_document {
struct Node;

struct TypeInfo;

struct Meta;

class Reader;

class Writer;

/**
 * @brief Max file shared by this implementation.
 */
inline constexpr int maxFile = 4 * 1024 * 1024;
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Max nodes shared by this implementation.
 */
inline constexpr int maxNodes = 32768;
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Assembly shared by this implementation.
 */
inline constexpr auto assembly =
    "IRConfigurator, Version=2.3.2.0, Culture=neutral, PublicKeyToken=null";
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Item class shared by this implementation.
 */
inline const QString itemClass = QStringLiteral("IRConfigurator.Data.ProntoMenuItem");
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Menu class shared by this implementation.
 */
inline const QString menuClass =
    QStringLiteral("IRConfigurator.Data.MenuFile`1[[") + itemClass + ", " + assembly + "]]";
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Item list class shared by this implementation.
 */
inline const QString itemListClass =
    QStringLiteral("System.Collections.Generic.List`1[[") + itemClass + ", " + assembly + "]]";
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Byte list class shared by this implementation.
 */
inline const QString byteListClass =
    QStringLiteral("System.Collections.Generic.List`1[[System.Byte, mscorlib, Version=4.0.0.0, "
                   "Culture=neutral, PublicKeyToken=b77a5c561934e089]]");
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/** @brief Value type used by this interface. */
using Value = std::shared_ptr<Node>;
} // namespace iredit::detail_ir_document

// namespace iredit

namespace iredit {
namespace detail_ir_document {}
using namespace detail_ir_document;

namespace detail_ir_document {}
using namespace detail_ir_document;
} // namespace iredit
