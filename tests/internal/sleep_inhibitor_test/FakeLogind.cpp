/**
 * @file FakeLogind.cpp
 * @brief Test-only logind manager retaining inhibition pipe descriptors.
 */
#include "FakeLogind.h"
#include "functions.h"

FakeLogind::~FakeLogind() {
    for (int fd : readers)
        ::close(fd);
}

bool FakeLogind::released() const {
    for (int fd : readers) {
        char b;
        if (::read(fd, &b, 1) != 0)
            return false;
    }
    return true;
}

QDBusUnixFileDescriptor FakeLogind::Inhibit(const QString &what, const QString &who,
                                            const QString &, const QString &mode) {
    ++calls;
    lastWhat = what;
    if (who != "dfreernet" || mode != "block")
        return {};
    int pair[2];
    if (::pipe2(pair, O_NONBLOCK | O_CLOEXEC))
        return {};
    readers.push_back(pair[0]);
    QDBusUnixFileDescriptor result(pair[1]);
    ::close(pair[1]);
    return result;
}
