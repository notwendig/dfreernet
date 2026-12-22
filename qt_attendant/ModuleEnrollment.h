/**
 * @file ModuleEnrollment.h
 * @brief Profile-driven initial bgm registration and registered startup coordinator.
 */
#pragma once
#include "StartupTables.h"
#include <QByteArray>
#include <QJsonObject>
#include <QSet>
#include <QStringList>

namespace attendant {
/**
 * @brief Profile-driven initial BGM registration and registered startup coordinator.
 */
class ModuleEnrollment {
  public:
    /**
     * @brief Applies the supplied configuration after validation.
     * @param profile Profile index.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configure(const QJsonObject &profile);
    /**
     * @brief Performs boot for module enrollment.
     * @param now Monotonic current time in milliseconds.
     */
    void boot(qint64 now);
    /**
     * @brief Performs allow automatic enrollment for module enrollment.
     * @param enabled Enabled supplied by the caller.
     */
    void allowAutomaticEnrollment(bool enabled);
    /**
     * @brief Returns live profile ready for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool liveProfileReady() const;
    /**
     * @brief Requests initial enrollment.
     */
    void requestInitialEnrollment();
    /**
     * @brief Returns the tick value.
     * @param now Monotonic current time in milliseconds.
     * @return The tick result.
     */
    QStringList tick(qint64 now);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return The receive result.
     */
    QStringList receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Performs fail for module enrollment.
     * @param reason Reason for the state transition.
     */
    void fail(const QString &reason);
    /**
     * @brief Returns running for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool running() const;
    /**
     * @brief Returns started for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool started() const;
    /**
     * @brief Returns configured for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configured() const;
    /**
     * @brief Returns registered restart for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool registeredRestart() const;
    /**
     * @brief Returns complete for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool complete() const;
    /**
     * @brief Returns configuration requested for this module enrollment.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configurationRequested() const;
    /**
     * @brief Returns error for this module enrollment.
     * @return The error result.
     */
    QString error() const;

  private:
    /**
     * @brief Tables retained by this instance.
     */
    StartupTables tables_;
    /**
     * @brief Expected identities retained by this instance.
     */
    QHash<unsigned, QByteArray> expectedIdentities_,
        receivedIdentities_ /**< @brief Received identities value or retained state. */;
    /**
     * @brief Tables started retained by this instance.
     */
    bool tablesStarted_ = false;
    /**
     * @brief Automatic retained by this instance.
     */
    bool automatic_ = true;
    /**
     * @brief Serial parts retained by this instance.
     */
    unsigned serialParts_ = 0;
    /**
     * @brief Initial requested retained by this instance.
     */
    bool initialRequested_ = false,
         initialBoot_ /**< @brief Initial boot value or retained state. */ = false,
         normalConfirmed_ /**< @brief Normal confirmed value or retained state. */ = false,
         discoveryEnded_ /**< @brief Discovery ended value or retained state. */ = false;
    /**
     * @brief Normal peers retained by this instance.
     */
    QHash<unsigned, QByteArray> normalPeers_;
    /**
     * @brief Serial retained by this instance.
     */
    QByteArray serial_, keys_ /**< @brief Keys value or retained state. */;
    /**
     * @brief Expected words retained by this instance.
     */
    QSet<quint16> expectedWords_,
        receivedWords_ /**< @brief Received words value or retained state. */;
    /**
     * @brief Running retained by this instance.
     */
    bool running_ = false, advertising_ /**< @brief Advertising value or retained state. */ = false,
         enumerated_ /**< @brief Enumerated value or retained state. */ = false,
         metadataSent_ /**< @brief Metadata sent value or retained state. */ = false;
    /**
     * @brief Started retained by this instance.
     */
    bool started_ = false;
    /**
     * @brief Configuration requested retained by this instance.
     */
    bool configurationRequested_ = false;
    /**
     * @brief Next advertisement retained by this instance.
     */
    qint64 nextAdvertisement_ = 0, deadline_ /**< @brief Deadline value or retained state. */ = 0,
           normalReadyAt_ /**< @brief Normal ready at value or retained state. */ = 0;
    /**
     * @brief Responses retained by this instance.
     */
    int responses_ = 0, advertisements_ /**< @brief Advertisements value or retained state. */ = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
};
} // namespace attendant
