/**
 * @file RegisteredResume.h
 * @brief Bounded verification of an already registered bgm identity.
 */
#pragma once
#include "StartupConfig.h"
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QStringList>

namespace attendant {
/**
 * @brief Bounded verification of an already registered BGM identity.
 */
class RegisteredResume {
  public:
    /** @brief Supported states or choices for state. */
    enum class State { /** @brief Waiting state or value. */ Waiting,
                       /** @brief Fingerprint state or value. */ Fingerprint,
                       /** @brief Identities state or value. */ Identities,
                       /** @brief Configuration state or value. */ Configuration,
                       /** @brief Flags state or value. */ Flags,
                       /** @brief Profiles state or value. */ Profiles,
                       /** @brief Jsm product state or value. */ JsmProduct,
                       /** @brief Eeprom location state or value. */ EepromLocation,
                       /** @brief Eeprom data state or value. */ EepromData,
                       /** @brief Ready state or value. */ Ready,
                       /** @brief Failed state or value. */ Failed };
    /**
     * @brief Applies the supplied configuration after validation.
     * @param profile Profile index.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configure(const QJsonObject &profile);
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Cancels registered resume.
     * @return The cancel result.
     */
    QStringList cancel();
    /**
     * @brief Begins registered resume.
     * @param now Monotonic current time in milliseconds.
     */
    void begin(qint64 now);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return The receive result.
     */
    QStringList receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Returns the tick value.
     * @param now Monotonic current time in milliseconds.
     * @return The tick result.
     */
    QStringList tick(qint64 now);
    /**
     * @brief Performs fail for registered resume.
     * @param error Error supplied by the caller.
     */
    void fail(const QString &error);
    /**
     * @brief Returns configured for this registered resume.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configured() const;
    /**
     * @brief Returns started for this registered resume.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool started() const;
    /**
     * @brief Returns running for this registered resume.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool running() const;
    /**
     * @brief Reports whether all required readiness conditions have been verified.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool ready() const;
    /**
     * @brief Returns state for this registered resume.
     * @return The state result.
     */
    State state() const;
    /**
     * @brief Returns error for this registered resume.
     * @return The error result.
     */
    QString error() const;

  private:
    /**
     * @brief Identities retained by this instance.
     */
    QHash<int, QByteArray> identities_;
    /**
     * @brief Values retained by this instance.
     */
    QList<QByteArray> values_;
    /**
     * @brief Flags retained by this instance.
     */
    QByteArray flags_, profiles_ /**< @brief Profiles value or retained state. */,
        networkKeys_ /**< @brief Network keys value or retained state. */,
        registration_ /**< @brief Registration value or retained state. */;
    /**
     * @brief Verify jsm registration retained by this instance.
     */
    bool verifyJsmRegistration_ = false;
    /**
     * @brief Eeprom step retained by this instance.
     */
    int eepromStep_ = 0;
    /**
     * @brief State retained by this instance.
     */
    State state_ = State::Waiting;
    /**
     * @brief Config retained by this instance.
     */
    StartupConfig config_;
    /**
     * @brief Start retained by this instance.
     */
    qint64 start_ = 0, deadline_ /**< @brief Deadline value or retained state. */ = 0,
           firstFingerprint_ /**< @brief First fingerprint value or retained state. */ = -1;
    /**
     * @brief Driver frames retained by this instance.
     */
    int driverFrames_ = 0, heartbeats_ /**< @brief Heartbeats value or retained state. */ = 0,
        identityStep_ /**< @brief Identity step value or retained state. */ = 0;
    /**
     * @brief Page open retained by this instance.
     */
    bool pageOpen_ = false,
         openConfirmed_ /**< @brief Open confirmed value or retained state. */ = false;
    /**
     * @brief Configured retained by this instance.
     */
    bool configured_ = false;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
    /**
     * @brief Returns identity request for this registered resume.
     * @return The identity request result.
     */
    QString identityRequest() const;
    /**
     * @brief Returns eeprom location request for this registered resume.
     * @return The eeprom location request result.
     */
    QString eepromLocationRequest() const;
    /**
     * @brief Returns the abort value.
     * @param error Error supplied by the caller.
     * @return The abort result.
     */
    QStringList abort(const QString &error);
};
} // namespace attendant
