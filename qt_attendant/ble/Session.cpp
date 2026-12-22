/**
 * @file Session.cpp
 * @brief Authenticated ble session enforcing proof, command order and freshness.
 */
#include "Session.h"
#include "../ble_protocol.h"
#include "../internal/ble_protocol/functions.h"

namespace attendant::ble {
Session::Session(QByteArray key) : key_(std::move(key)) {}

bool Session::authenticated() const {
    return authenticated_;
}

bool Session::locked() const {
    return failures_ >= 3;
}

quint32 Session::acknowledged() const {
    return sequence_;
}
} // namespace attendant::ble

namespace attendant::ble {
QByteArray Session::connect(qint64 now) {
    disconnect();
    challenge_ = randomBytes(16);
    authDeadline_ = now + 60000;
    return challenge_;
}
} // namespace attendant::ble

namespace attendant::ble {
void Session::disconnect() {
    authenticated_ = false;
    sequence_ = 0;
    failures_ = 0;
    challenge_.clear();
    authDeadline_ = 0;
}
} // namespace attendant::ble

namespace attendant::ble {
bool Session::authenticate(const QByteArray &tag, qint64 now) {
    if (locked() || challenge_.size() != 16 || now > authDeadline_ || authenticated_)
        return false;
    const auto expected = authenticationTag(key_, challenge_);
    unsigned difference = unsigned(tag.size() != 16 || expected.size() != 16);
    for (int i = 0; i < 16; ++i)
        difference |=
            quint8(i < tag.size() ? tag[i] : 0) ^ quint8(i < expected.size() ? expected[i] : 0);
    if (difference) {
        ++failures_;
        return false;
    }
    authenticated_ = true;
    return true;
}
} // namespace attendant::ble

namespace attendant::ble {
std::optional<Command> Session::accept(const QByteArray &data, quint32 now, quint32 generation) {
    if (!authenticated_ || data.size() < 18 || data.size() > 20)
        return {};
    const auto payload = data.left(data.size() - 8);
    const auto expected =
        QMessageAuthenticationCode::hash(QByteArrayLiteral("dfreernet.bgmble.command.v1") +
                                             challenge_ + payload,
                                         key_, QCryptographicHash::Sha256)
            .left(8);
    unsigned difference = 0;
    for (int i = 0; i < 8; ++i)
        difference |= quint8(expected[i]) ^ quint8(data[data.size() - 8 + i]);
    if (difference) {
        if (++failures_ >= 3)
            authenticated_ = false;
        return {};
    }
    const auto command = decodeCommand(payload);
    if (!command || command->sequence <= sequence_ ||
        command->generation != (generation & 0xffff) || ((now - command->tick) & 0xffffff) > 200)
        return {};
    sequence_ = command->sequence;
    return command;
}
} // namespace attendant::ble
