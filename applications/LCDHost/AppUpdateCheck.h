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

#ifndef APPUPDATECHECK_H
#define APPUPDATECHECK_H

#include <QByteArray>
#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

// Tells when GitHub has a newer release of LCDHost. When enabled (setting
// "updates/check", on unless turned off), it asks the GitHub API for the
// latest release over HTTPS, at most once a day. It never downloads or runs
// anything: it only gives the new version and the address of its release
// page, which it builds itself.
class AppUpdateCheck : public QObject
{
    Q_OBJECT

public:
    explicit AppUpdateCheck(QObject *parent = nullptr);

    static bool enabled();
    static void setEnabled(bool on);

    // Announces the newer version found by an earlier check, if any, then
    // asks GitHub again if the last check is a day old.
    void checkIfDue();

    // The version ("0.5.0") of the release described by reply, a reply of
    // the GitHub API, if it is newer than current; an empty string
    // otherwise. Only a published release tagged "vX.Y.Z" counts.
    static QString newerRelease(const QByteArray &reply, const QString &current);
    // The version if it is a "X.Y.Z" newer than current, else an empty string.
    static QString newerVersion(const QString &version, const QString &current);
    // The release page of a version.
    static QString releasePage(const QString &version);

signals:
    void updateAvailable(const QString &version, const QString &page);

private slots:
    void finished(QNetworkReply *reply);

private:
    QNetworkAccessManager *network_;
    bool busy_;
};

#endif // APPUPDATECHECK_H
