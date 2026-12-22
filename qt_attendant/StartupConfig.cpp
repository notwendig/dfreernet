/**
 * @file StartupConfig.cpp
 * @brief Bounded startup configuration exchange after verified bgm registration.
 */
#include "StartupConfig.h"
#include "internal/StartupConfig/functions.h"
#include <array>

namespace attendant {
/** @brief Implementation details for attendant::detail_StartupConfig. */
namespace detail_StartupConfig {

QString requestAt(int index) {
    return "780#" + QString::fromLatin1(exchanges[index].request);
}
} // namespace detail_StartupConfig

using namespace detail_StartupConfig;

QString StartupConfig::begin(qint64 now) {
    reset();
    state_ = State::Loading;
    deadline_ = now + 1000;
    return requestAt(0);
}

QString StartupConfig::receive(quint32 id, const QByteArray &data, qint64 now) {
    tick(now);
    if (state_ != State::Loading || id != 0x793 || data.size() != 8)
        return {};
    const auto expected = QByteArray::fromHex(exchanges[step_].reply);
    if ((static_cast<unsigned char>(data[0]) & 0xf0) == 0xc0 &&
        (static_cast<unsigned char>(data[0]) & 15) == 0 && data.mid(1, 3) == expected.mid(1, 3)) {
        state_ = State::Failed;
        error_ = QStringLiteral("Configuration request rejected");
        return {};
    }
    const bool matches =
        exchanges[step_].variable ? data.left(4) == expected.left(4) : data == expected;
    if (!matches)
        return {};
    values_[step_] = data.mid(4);
    ++step_;
    if (step_ == int(exchanges.size())) {
        state_ = State::Ready;
        return {};
    }
    deadline_ = now + 1000;
    return requestAt(step_);
}

void StartupConfig::tick(qint64 now) {
    if (state_ == State::Loading && now >= deadline_) {
        state_ = State::Failed;
        error_ = QStringLiteral("Configuration response timed out");
    }
}

void StartupConfig::reset() {
    step_ = 0;
    deadline_ = 0;
    state_ = State::Waiting;
    error_.clear();
    for (auto &value : values_)
        value.clear();
}

QByteArray StartupConfig::value(int index) const {
    return index >= 0 && index < int(exchanges.size()) ? values_[index] : QByteArray();
}
} // namespace attendant

namespace attendant {
StartupConfig::State StartupConfig::state() const {
    return state_;
}

QString StartupConfig::error() const {
    return error_;
}
} // namespace attendant
