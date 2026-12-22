/**
 * @file Database.h
 * @brief Scoped read-only sqlite connection for the bundled resource catalog.
 */
#pragma once
#include "types.h"

namespace rnet::detail_runtime_resources {
/**
 * @brief Scoped read-only SQLite connection for the bundled resource catalog.
 */
class Database {
    /**
     * @brief Name retained by this instance.
     */
    QString name_;

  public:
    /**
     * @brief Db retained by this instance.
     */
    QSqlDatabase db;
    /**
     * @brief Constructs scoped read-only sqlite connection for the bundled resource catalog.
     * @param path Input or destination filesystem path.
     * @param readonly Whether to open the database read-only.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit Database(const QString &path = {}, bool readonly = true);
    /**
     * @brief Releases the resources owned by this database instance.
     */
    ~Database();
    /**
     * @brief Returns the query value.
     * @param sql Sql supplied by the caller.
     * @return The query result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    QSqlQuery query(const char *sql);
};
} // namespace rnet::detail_runtime_resources
