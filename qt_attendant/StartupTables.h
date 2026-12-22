/**
 * @file StartupTables.h
 * @brief Profile table-transfer schedule and validation state.
 */
#pragma once
#include <QHash>
#include <QJsonArray>
#include <QStringList>
#include <QVector>

namespace attendant {
/**
 * @brief Profile table-transfer schedule and validation state.
 */
class StartupTables {
  public:
    /**
     * @brief Applies the supplied configuration after validation.
     * @param records Records supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configure(const QJsonArray &records);
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Begins startup tables.
     * @param now Monotonic current time in milliseconds.
     */
    void begin(qint64 now);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void receive(quint32 id, const QByteArray &data);
    /**
     * @brief Returns the tick value.
     * @param now Monotonic current time in milliseconds.
     * @return The tick result.
     */
    QStringList tick(qint64 now);
    /**
     * @brief Returns configured for this startup tables.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configured() const;
    /**
     * @brief Returns complete for this startup tables.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool complete() const;
    /**
     * @brief Returns error for this startup tables.
     * @return The error result.
     */
    QString error() const;

  private:
    /**
     * @brief Local aggregate holding record.
     */
    struct Record {      /**
                          * @brief Id retained by this instance.
                          */
        quint32 id;      /**
                          * @brief Data retained by this instance.
                          */
        QByteArray data; /**
                          * @brief Offset retained by this instance.
                          */
        qint64 offset;
    };

    /**
     * @brief Local aggregate holding stage.
     */
    struct Stage { /**
                    * @brief Own retained by this instance.
                    */
        QVector<Record> own,
            peers /**< @brief Peers value or retained state. */; /**
                                                                  * @brief Duration retained by this
                                                                  * instance.
                                                                  */
        qint64 duration = 0;
    };

    /**
     * @brief Stages retained by this instance.
     */
    QVector<Stage> stages_;
    /**
     * @brief Seen retained by this instance.
     */
    QVector<QVector<bool>> seen_;
    /**
     * @brief Stage retained by this instance.
     */
    int stage_ = -1, sent_ /**< @brief Sent value or retained state. */ = 0;
    /**
     * @brief Started retained by this instance.
     */
    qint64 started_ = 0,
           overallDeadline_ /**< @brief Overall deadline value or retained state. */ = 0;
    /**
     * @brief Complete retained by this instance.
     */
    bool complete_ = false;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
};
} // namespace attendant
