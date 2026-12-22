/*
  This file is part of LCDHost.

  LCDHost is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  LCDHost is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with LCDHost.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "AppUpdateCheck.h"

#include <QDateTime>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>
#include <QVersionNumber>

static const char kLatestRelease[] =
    "https://api.github.com/repos/LokLakh-s/LCDHost-Revival/releases/latest";
static const char kReleasePage[] =
    "https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v%1";
// A release with its notes and file list is a few tens of kB.
static const qint64 kMaxReply = 1024 * 1024;
static const int kDay = 24 * 3600;

AppUpdateCheck::AppUpdateCheck(QObject *parent)
    : QObject(parent)
    , network_(new QNetworkAccessManager(this))
    , busy_(false)
{
    // Qt does not follow a redirect from HTTPS to HTTP.
    connect(network_, &QNetworkAccessManager::finished, this, &AppUpdateCheck::finished);
}

bool AppUpdateCheck::enabled()
{
    return QSettings().value("updates/check", true).toBool();
}

void AppUpdateCheck::setEnabled(bool on)
{
    QSettings().setValue("updates/check", on);
}

void AppUpdateCheck::checkIfDue()
{
    if (busy_ || !enabled())
        return;
    QSettings settings;
    const QString known = newerVersion(settings.value("updates/latest").toString(), VERSION);
    if (!known.isEmpty())
        emit updateAvailable(known, releasePage(known));

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime last = settings.value("updates/lastCheck").toDateTime();
    if (last.isValid() && last <= now && last.secsTo(now) < kDay)
        return;
    // Also after a failure: the next try is a day later.
    settings.setValue("updates/lastCheck", now);

    QNetworkRequest request(QUrl(QString::fromLatin1(kLatestRelease)));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("LCDHost/%1").arg(VERSION));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(30000);
    busy_ = true;
    network_->get(request);
}

void AppUpdateCheck::finished(QNetworkReply *reply)
{
    busy_ = false;
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "Update check failed:" << reply->errorString();
        return;
    }
    const QString version = newerRelease(reply->read(kMaxReply), VERSION);
    QSettings().setValue("updates/latest", version);
    if (version.isEmpty()) {
        qDebug("Update check: LCDHost %s is the latest release", VERSION);
        return;
    }
    qDebug() << "Update check: LCDHost" << version << "is available";
    emit updateAvailable(version, releasePage(version));
}

QString AppUpdateCheck::newerRelease(const QByteArray &reply, const QString &current)
{
    const QJsonObject release = QJsonDocument::fromJson(reply).object();
    if (release.value("draft").toBool() || release.value("prerelease").toBool())
        return QString();
    static const QRegularExpression tag(QStringLiteral("^v([0-9]+\\.[0-9]+\\.[0-9]+)$"));
    const QRegularExpressionMatch match = tag.match(release.value("tag_name").toString());
    return match.hasMatch() ? newerVersion(match.captured(1), current) : QString();
}

QString AppUpdateCheck::newerVersion(const QString &version, const QString &current)
{
    static const QRegularExpression form(QStringLiteral("^[0-9]+\\.[0-9]+\\.[0-9]+$"));
    if (!form.match(version).hasMatch())
        return QString();
    return QVersionNumber::fromString(version) > QVersionNumber::fromString(current)
        ? version : QString();
}

QString AppUpdateCheck::releasePage(const QString &version)
{
    return QString::fromLatin1(kReleasePage).arg(version);
}
