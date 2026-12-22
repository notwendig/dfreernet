/**
 * @file CanFrameTable.h
 * @brief Can traffic table retaining counts, payloads, sorting and column layout.
 */
#pragma once
#include <QElapsedTimer>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <functional>
#include <map>

namespace rnet::qt {
/**
 * @brief CAN traffic table retaining counts, payloads, sorting and column layout.
 */
class CanFrameTable final : public QTableWidget {
  public:
    /** @brief Supported states or choices for average unit. */
    enum class AverageUnit { /** @brief Hertz state or value. */ Hertz,
                             /** @brief Milliseconds state or value. */ Milliseconds };
    /**
     * @brief Constructs can traffic table retaining counts, payloads, sorting and column layout.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @param name Display, object or resource name.
     * @param font Font supplied by the caller.
     */
    explicit CanFrameTable(QWidget *parent, const char *name, const QFont &font);
    /**
     * @brief Releases the resources owned by this can frame table instance.
     */
    ~CanFrameTable() override;
    /**
     * @brief Performs observe for can frame table.
     * @param id Protocol, parameter or resource identifier.
     * @param dlc Dlc supplied by the caller.
     * @param payload Payload supplied by the caller.
     */
    void observe(const QString &id, unsigned dlc, const QString &payload);
    /**
     * @brief Resets counts.
     */
    void resetCounts();
    /**
     * @brief Refreshes can frame table.
     */
    void refresh();
    /**
     * @brief Updates translated labels for can frame table.
     */
    void retranslate();
    /**
     * @brief Updates average unit.
     * @param unit Unit supplied by the caller.
     */
    void setAverageUnit(AverageUnit unit);

  private:
    /**
     * @brief Local aggregate holding count.
     */
    struct Count {
        /**
         * @brief Frames retained by this instance.
         */
        quint64 frames = 0;
        /**
         * @brief Dlc retained by this instance.
         */
        unsigned dlc = 0;
        /**
         * @brief Payload retained by this instance.
         */
        QString payload;
    };

    /**
     * @brief Counts retained by this instance.
     */
    std::map<QString, Count> counts_;
    /**
     * @brief Elapsed retained by this instance.
     */
    QElapsedTimer elapsed_;
    /**
     * @brief Layout key retained by this instance.
     */
    QString layoutKey_;
    /**
     * @brief Sort key retained by this instance.
     */
    QString sortKey_;
    /**
     * @brief Layout save timer retained by this instance.
     */
    QTimer *layoutSaveTimer_ = nullptr;
    /**
     * @brief Layout dirty retained by this instance.
     */
    bool layoutDirty_ = false;
    /**
     * @brief Average unit retained by this instance.
     */
    AverageUnit averageUnit_ = AverageUnit::Hertz;
    /**
     * @brief Updates averages.
     */
    void updateAverages();
    /**
     * @brief Saves layout.
     */
    void saveLayout();
};
} // namespace rnet::qt
