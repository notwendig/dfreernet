/**
 * @file Session.h
 * @brief Authenticated ble session enforcing proof, command order and freshness.
 */
#pragma once
#include "Command.h"
#include <QByteArray>
#include <QString>
#include <optional>

namespace attendant::ble {
/**
 * @brief Authenticated BLE session enforcing proof, command order and freshness.
 */
class Session {
  public:
    /**
     * @brief Creates a disconnected session and takes ownership of its authentication key.
     * @param key Shared authentication key, copied or moved into this instance; never logged.
     */
    explicit Session(QByteArray key);
    /**
     * @brief Clears previous session state and starts a new authentication interval.
     * @param now Monotonic current time in milliseconds.
     * @return Fresh 16-byte challenge to send to the peer.
     * @post Authentication, sequence and failure counters are reset; the challenge expires
     *       60 seconds after @p now.
     */
    QByteArray connect(qint64 now);
    /**
     * @brief Clears authentication, challenge, deadline, sequence and failure counters.
     */
    void disconnect();
    /**
     * @brief Checks the peer's authentication response for the current challenge.
     * @param tag Authentication tag received from the peer.
     * @param now Monotonic current time in milliseconds.
     * @retval true The response is valid and the session becomes authenticated.
     * @retval false No active challenge, expired deadline, existing authentication,
     *               lockout or invalid response prevented authentication.
     * @note Invalid tags increment the shared failure counter; three failures lock the session
     *       until disconnect() or connect() resets it.
     */
    bool authenticate(const QByteArray &tag, qint64 now);
    /**
     * @brief Validates and acknowledges an authenticated command without executing it.
     * @param data Encoded command and authentication tag received from the peer.
     * @param now Current session tick in milliseconds, compared modulo 24 bits.
     * @param generation Expected controller generation; only its low 16 bits are compared.
     * @return Decoded command when authentication, sequence, generation and freshness checks
     *         pass; otherwise std::nullopt. Accepted commands advance acknowledged().
     * @note Invalid authentication tags increment the failure counter and revoke authentication
     *       at three failures. Rejected format, sequence, generation and age checks do not.
     */
    std::optional<Command> accept(const QByteArray &data, quint32 now, quint32 generation);
    /**
     * @brief Reports whether command acceptance is currently authenticated.
     * @return True after successful authentication and before disconnect or revocation.
     */
    bool authenticated() const;
    /**
     * @brief Reports authentication lockout after repeated invalid tags.
     * @return True once the shared failure counter reaches three.
     */
    bool locked() const;
    /**
     * @brief Returns the last accepted command sequence.
     * @return Accepted sequence number, or zero after session reset.
     */
    quint32 acknowledged() const;

  private:
    /**
     * @brief Key retained by this instance.
     */
    QByteArray key_, challenge_ /**< @brief Challenge value or retained state. */;
    /**
     * @brief Auth deadline retained by this instance.
     */
    qint64 authDeadline_ = 0;
    /**
     * @brief Sequence retained by this instance.
     */
    quint32 sequence_ = 0;
    /**
     * @brief Failures retained by this instance.
     */
    int failures_ = 0;
    /**
     * @brief Authenticated retained by this instance.
     */
    bool authenticated_ = false;
};
} // namespace attendant::ble
