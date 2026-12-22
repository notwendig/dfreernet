/**
 * @file FakeIdle.h
 * @brief Test-only d-bus idle-inhibition service.
 */
#pragma once
#include "types.h"

/**
 * @brief Test-only D-Bus idle-inhibition service.
 */
class FakeIdle final : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")
  public:
    /**
     * @brief Calls retained by this instance.
     */
    int calls = 0, releases /**< @brief Releases value or retained state. */ =
                       0; /**
                           * @brief Cookie retained by this instance.
                           */
    quint32 cookie = 0;   /**
                           * @brief Delayed retained by this instance.
                           */
    bool delayed = false; /**
                           * @brief Pending retained by this instance.
                           */
    QDBusMessage pending;
    /**
     * @brief Performs answer for fake idle.
     */
    void answer();
  public slots:
    /**
     * @brief Returns the inhibit value.
     * @param text Input or display text.
     * @param textArgument2 Text argument2 supplied by the caller.
     * @return The inhibit result.
     */
    quint32 Inhibit(const QString &text, const QString &textArgument2);
    /**
     * @brief Performs un inhibit for fake idle.
     * @param value Value to read, display or apply.
     */
    void UnInhibit(quint32 value);
};
