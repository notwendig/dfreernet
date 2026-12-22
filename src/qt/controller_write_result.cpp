/**
 * @file controller_write_result.cpp
 * @brief Controller write result operations.
 */
#include "controller_write_result.h"

namespace rnet::qt {
bool verified_controller_write(const QString &output) {
    static const QRegularExpression target(
        QStringLiteral("^TARGET_VERIFIED node=([23]) files=([1-9][0-9]*)$"),
        QRegularExpression::MultilineOption);
    auto matches = target.globalMatch(output);
    if (!matches.hasNext())
        return false;
    const auto match = matches.next();
    if (matches.hasNext())
        return false;
    const auto node = match.captured(1), files = match.captured(2);
    const QRegularExpression released("^RELEASE_VERIFIED node=" + node + " owner_status=0$",
                                      QRegularExpression::MultilineOption);
    const QRegularExpression complete("^COMPLETE write verified_files=" + files + " node=" + node +
                                          "$",
                                      QRegularExpression::MultilineOption);
    const auto release = released.match(output), done = complete.match(output);
    return release.hasMatch() && done.hasMatch() &&
           release.capturedStart() > match.capturedStart() &&
           done.capturedStart() > release.capturedStart();
}
} // namespace rnet::qt
