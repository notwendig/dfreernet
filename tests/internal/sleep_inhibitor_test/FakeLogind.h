/**
 * @file FakeLogind.h
 * @brief Test-only logind manager retaining inhibition pipe descriptors.
 */
#pragma once
#include "types.h"
#include <vector>

/** @brief Test-only logind manager retaining inhibition pipe descriptors. */
class FakeLogind final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Manager")
  public:
    /**
     * @brief Readers shared by this implementation.
     */
    std::vector<int> readers; /**
                               * @brief Last what shared by this implementation.
                               */
    QString lastWhat;         /**
                               * @brief Calls shared by this implementation.
                               */
    int calls = 0;
    /**
     * @brief Releases the resources owned by this fake logind instance.
     */
    ~FakeLogind();
    /**
     * @brief Returns released for this fake logind.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool released() const;
  public slots:
    /**
     * @brief Returns the inhibit value.
     * @param what What supplied by the caller.
     * @param who Who supplied by the caller.
     * @param text Input or display text.
     * @param mode Requested controller or display mode.
     * @return The inhibit result.
     */
    QDBusUnixFileDescriptor Inhibit(const QString &what, const QString &who, const QString &text,
                                    const QString &mode);
};
