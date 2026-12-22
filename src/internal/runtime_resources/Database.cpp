/**
 * @file Database.cpp
 * @brief Scoped read-only sqlite connection for the bundled resource catalog.
 */
#include "Database.h"
#include "functions.h"

namespace rnet::detail_runtime_resources {
Database::Database(const QString &path, bool readonly) {
    ensureCoreApplication();
    name_ = QUuid::createUuid().toString();
    db = QSqlDatabase::addDatabase("QSQLITE", name_);
    if (readonly)
        db.setConnectOptions("QSQLITE_OPEN_READONLY");
    db.setDatabaseName(path.isEmpty() ? databasePath() : path);
    if (!db.open())
        throw std::runtime_error(
            ("Cannot open bundled SQLite database: " + db.lastError().text()).toStdString());
    auto check = query("PRAGMA user_version");
    if (!check.next() || check.value(0).toInt() != 1)
        throw std::runtime_error("Unsupported bundled database version");
}

Database::~Database() {
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(name_);
}

QSqlQuery Database::query(const char *sql) {
    QSqlQuery q(db);
    if (!q.exec(QString::fromUtf8(sql)))
        throw std::runtime_error(("Catalog query failed: " + q.lastError().text()).toStdString());
    return q;
}
} // namespace rnet::detail_runtime_resources
