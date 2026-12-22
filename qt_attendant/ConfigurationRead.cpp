/**
 * @file ConfigurationRead.cpp
 * @brief Asynchronous reader and cache manager for controller ui configuration.
 */
#include "ConfigurationRead.h"
#include "../src/repository_read_policy.h"
#include "ConfiguredNames.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>

namespace attendant {
ConfigurationRead::ConfigurationRead(QObject *parent) : QObject(parent) {
    deadline_.setSingleShot(true);
    deadline_.setInterval(120000);
    cancelDeadline_.setSingleShot(true);
    cancelDeadline_.setInterval(4000);
    connect(&deadline_, &QTimer::timeout, this, [this] {
        error_ = QStringLiteral("Configuration read exceeded deadline");
        cancel(true);
    });
    connect(&cancelDeadline_, &QTimer::timeout, this, [this] {
        allowRequests_ = false;
        process_.kill();
    });
    connect(&process_, &QProcess::readyReadStandardOutput, this, &ConfigurationRead::readOutput);
    connect(&process_, &QProcess::readyReadStandardError, this,
            [this] { errors_ = (errors_ + process_.readAllStandardError()).right(4096); });
    connect(&process_, &QProcess::finished, this, &ConfigurationRead::finish);
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            active_ = allowRequests_ = false;
            deadline_.stop();
            emit failed(process_.errorString());
            emit changed();
        }
    });
}

ConfigurationRead::~ConfigurationRead() {
    allowRequests_ = false;
    if (process_.state() != QProcess::NotRunning) {
        process_.kill();
        process_.waitForFinished(500);
    }
}

void ConfigurationRead::configure(const QString &helper, const QString &cache,
                                  const QString &fingerprint) {
    helper_ = helper;
    cache_ = cache;
    fingerprint_ = fingerprint;
    QFile input(cache_ + "/labels.json");
    if (input.open(QIODevice::ReadOnly) && input.size() <= 65536) {
        const auto cached = QJsonDocument::fromJson(input.readAll()).object();
        ConfiguredNames names;
        if (cached.value("fingerprint").toString() == fingerprint_ &&
            names.load(cached.value("labels").toObject()))
            emit namesAvailable(cached.value("labels").toObject(), false);
    }
}

void ConfigurationRead::start() {
    if (active_)
        return;
    error_.clear();
    errors_.clear();
    output_.clear();
    complete_ = released_ = cancelled_ = releaseOnly_ = false;
    if (!QFileInfo(helper_).isExecutable() || !QDir().mkpath(cache_)) {
        emit failed(QStringLiteral("Configuration reader or private cache is unavailable"));
        return;
    }
    if (!QFile::setPermissions(cache_, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                           QFileDevice::ExeOwner)) {
        emit failed(QStringLiteral("Cannot protect private configuration cache"));
        return;
    }
    job_ = cache_ + "/read-" + QUuid::createUuid().toString(QUuid::Id128);
    active_ = allowRequests_ = true;
    process_.setProgram(helper_);
    process_.setArguments({"--stdio", job_, "read"});
    process_.start();
    deadline_.start();
    emit changed();
}

void ConfigurationRead::cancel(bool release) {
    if (!active_)
        return;
    cancelled_ = true;
    releaseOnly_ = release;
    allowRequests_ = release;
    deadline_.stop();
    if (release) {
        process_.terminate();
        cancelDeadline_.start();
    } else
        process_.kill();
}

void ConfigurationRead::fail(const QString &message) {
    error_ = message;
    cancelled_ = false;
    allowRequests_ = false;
    process_.kill();
}

void ConfigurationRead::readOutput() {
    output_ += process_.readAllStandardOutput();
    if (output_.size() > 65536) {
        fail(QStringLiteral("Configuration reader output exceeded limit"));
        return;
    }
    static const QRegularExpression frame(
        QStringLiteral("^TX ([0-9A-Fa-f]{1,8})#((?:[0-9A-Fa-f]{2}){0,8})$"));
    static const QRegularExpression complete(QStringLiteral(
        "^COMPLETE mode=read files=[1-9][0-9]* errors=0 cancelled=0 candidate_selectors=[0-9]+$"));
    while (output_.contains('\n')) {
        const auto pos = output_.indexOf('\n');
        const auto line = QString::fromUtf8(output_.left(pos)).trimmed();
        output_.remove(0, pos + 1);
        if (line.startsWith("TX ")) {
            const auto match = frame.match(line);
            if (!match.hasMatch()) {
                fail(QStringLiteral("Invalid configuration reader request"));
                return;
            }
            const auto id = match.captured(1).toUInt(nullptr, 16);
            const auto data = QByteArray::fromHex(match.captured(2).toLatin1());
            const auto *bytes = reinterpret_cast<const std::uint8_t *>(data.constData());
            if (!rnet::repository_read_allowed(id, bytes, std::size_t(data.size()))) {
                fail(QStringLiteral("Configuration reader requested a non-read frame"));
                return;
            }
            if (permitsRequests() && (!releaseOnly_ || rnet::repository_release_allowed(
                                                           id, bytes, std::size_t(data.size()))))
                emit requestFrame(id, data);
        } else if (complete.match(line).hasMatch())
            complete_ = true;
        else if (line.startsWith("RELEASE_VERIFIED node=") && line.endsWith(" owner_status=0"))
            released_ = true;
    }
}

void ConfigurationRead::receive(quint32 id, const QByteArray &data) {
    if (!permitsRequests() || process_.state() != QProcess::Running || data.size() > 8)
        return;
    bool reply = id >= 0x790 && id < 0x79f;
    for (unsigned node = 0; node < 15 && !reply; ++node)
        reply = (id & 0xfffe0000) == (((0x790 + node) << 18) | 0x20000);
    if (!reply)
        return;
    if (process_.bytesToWrite() > 65536) {
        fail(QStringLiteral("Configuration reader input exceeded limit"));
        return;
    }
    process_.write("RX " + QByteArray::number(id, 16) + "#" + data.toHex() + "\n");
}

void ConfigurationRead::finish(int code, QProcess::ExitStatus status) {
    readOutput();
    deadline_.stop();
    cancelDeadline_.stop();
    active_ = allowRequests_ = false;
    if (cancelled_ && error_.isEmpty()) {
        emit changed();
        return;
    }
    if (code == 0 && status == QProcess::NormalExit && complete_ && released_ && error_.isEmpty()) {
        QFile input(job_ + "/configuration-labels.json");
        ConfiguredNames checked;
        QJsonObject labels;
        if (input.open(QIODevice::ReadOnly) && input.size() <= 65536)
            labels = QJsonDocument::fromJson(input.readAll()).object();
        if (checked.load(labels)) {
            QSaveFile output(cache_ + "/labels.json");
            if (output.open(QIODevice::WriteOnly)) {
                output.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
                const auto bytes =
                    QJsonDocument(QJsonObject{{"fingerprint", fingerprint_}, {"labels", labels}})
                        .toJson();
                if (output.write(bytes) == bytes.size())
                    output.commit();
            }
            emit namesAvailable(labels, true);
            emit changed();
            return;
        }
        error_ = QStringLiteral("Configuration display names are missing or invalid");
    }
    auto message = error_.isEmpty() ? QString::fromUtf8(errors_).trimmed().left(500) : error_;
    if (message.isEmpty())
        message =
            QStringLiteral("Configuration read did not complete with verified access release");
    emit failed(message);
    emit changed();
}
} // namespace attendant

namespace attendant {
bool ConfigurationRead::active() const {
    return active_;
}

bool ConfigurationRead::permitsRequests() const {
    return active_ && allowRequests_;
}
} // namespace attendant
