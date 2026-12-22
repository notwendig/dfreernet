/**
 * @file FakeIdle.cpp
 * @brief Test-only d-bus idle-inhibition service.
 */
#include "FakeIdle.h"
#include "functions.h"

void FakeIdle::answer() {
    QDBusConnection::sessionBus().send(
        pending.createReply(QList<QVariant>{QVariant::fromValue(cookie)}));
}

quint32 FakeIdle::Inhibit(const QString &, const QString &) {
    ++calls;
    ++cookie;
    if (delayed) {
        setDelayedReply(true);
        pending = message();
    }
    return cookie;
}

void FakeIdle::UnInhibit(quint32 value) {
    if (value == cookie)
        ++releases;
}
