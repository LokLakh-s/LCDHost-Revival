/*
  Copyright (c) 2009-2016 Johan Lindh <johan@linkdata.se>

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

#include "LH_RSSFeed.h"

#include <QDebug>
#include <QPainter>
#include <QDesktopServices>
#include <QNetworkProxyQuery>
#include <QNetworkReply>

LH_RSSFeed::LH_RSSFeed(QString feedUrl, int refreshTime, int delayTime) :
    nowshowing_(-1),
    switchwait_(0),
    nam_(0),
    failed_(false),
    refresh_(refreshTime),
    delay_(delayTime)
{
    nam_ = new QNetworkAccessManager(this);
    lastrefresh_ = QDateTime::currentDateTime();
    lastopen_.start();
    lastmove_.start();
    url_ = QUrl::fromUserInput(feedUrl);

    QObject::connect(nam_, SIGNAL(finished(QNetworkReply*)), this, SLOT(finished(QNetworkReply*)));

    if(feedUrl!="") fetch();

    notifyTimer_.start();
}

static const RSSItem empty_rss_item;

RSSItem LH_RSSFeed::item(int mod)
{
    if( nowshowing_ >= 0 && nowshowing_ < items_.size() )
    {
        int index = nowshowing_ + mod;
        while( index >= items_.size() ) index -= items_.size();
        while( index < 0 ) index += items_.size();

        return items_.at(index);
    }
    return empty_rss_item;
}

void LH_RSSFeed::openItem(int mod)
{
    if( lastopen_.elapsed() > 200 )
    {
        if( nowshowing_ >= 0 && nowshowing_ < items_.size() )
        {
            int index = nowshowing_ + mod;
            if( index >= items_.size() ) index = 0;
            if( index < 0 ) index = items_.size()-1;

            // Only web pages: the link comes from the feed, and other
            // schemes (file:, protocol handlers) could start programs.
            const QUrl link = QUrl::fromUserInput(items_.at(index).link);
            lastopen_.restart();
            if (link.scheme() == "http" || link.scheme() == "https")
                QDesktopServices::openUrl(link);
            else
                qWarning() << "LH_RSSFeed: not opening" << link.toString() << "(not a web page)";
        }
    }
}

void LH_RSSFeed::moveNext()
{
    if(lastmove_.elapsed()<=200) return;
    switchwait_ = 0;
    if( nowshowing_ >= 0 && nowshowing_ < items_.size() )
    {
        ++ nowshowing_;
        if( nowshowing_ >= items_.size() ) nowshowing_ = 0;
        lastmove_.restart();
        emit changed();
    }
}
void LH_RSSFeed::moveBack()
{
    if(lastmove_.elapsed()<=200) return;
    switchwait_ = 0;
    if( nowshowing_ >= 0 && nowshowing_ < items_.size() )
    {
        -- nowshowing_;
        if( nowshowing_ < 0 ) nowshowing_ = items_.size()-1;
        lastmove_.restart();
        emit changed();
    }
}

int LH_RSSFeed::refresh()
{
    return refresh_;
}
void LH_RSSFeed::setRefresh(int r)
{
    if(refresh_ != r)
    {
        refresh_ = r;
        //requestPolling();
        emit refreshChanged();
    }
}

int LH_RSSFeed::delay()
{
    return delay_;
}
void LH_RSSFeed::setDelay(int d)
{
    if(delay_ != d)
    {
        delay_ = d;
        //requestPolling();
        emit delayChanged();
    }
}

QString LH_RSSFeed::url()
{
    return url_.toString();
}
void LH_RSSFeed::setUrl(QString u)
{
    if(url_.toString() != u)
    {
        url_.setUrl( u );
        items_.clear();
        emit urlChanged();
        fetch();
    }
}


void LH_RSSFeed::connect(QObject* intrfce)
{
    if (!connections_.contains(intrfce))
        connections_.append(intrfce);
}

int LH_RSSFeed::connections()
{
    return connections_.count();
}

bool LH_RSSFeed::release(QObject* intrfce)
{
    if (connections_.contains(intrfce))
    {
        connections_.removeAt(connections_.indexOf(intrfce));
        return true;
    }
    else
        return false;
}

int LH_RSSFeed::notify(int code,void* param)
{
    Q_UNUSED(param);

    if( code & LH_NOTE_SECOND  && notifyTimer_.elapsed() >= 1000)
    {
        notifyTimer_.restart();
        if( lastrefresh_.addSecs(60*refresh_) < QDateTime::currentDateTime() )
        {
            lastrefresh_ = QDateTime::currentDateTime();
            fetch();
        }

        if( ++switchwait_ >= delay_ )
        {
            switchwait_ = 0;
            if( nowshowing_ >= 0 && nowshowing_ < items_.size() )
            {
                ++ nowshowing_;
                if( nowshowing_ >= items_.size() ) nowshowing_ = 0;
                emit changed();
            }
        }
    }
    return LH_NOTE_SECOND;
}

void LH_RSSFeed::fetch()
{
    lastrefresh_ = QDateTime::currentDateTime();
    if (reply_)
        reply_->abort();
    // Keep showing the current items while they are refreshed.
    if (items_.isEmpty() || failed_)
    {
        failed_ = false;
        items_.clear();
        nowshowing_ = -1;
        switchwait_ = 0;
        emit begin();
    }
    if (url_.isEmpty())
        return;

    QNetworkProxyQuery npq(url_);
    QList<QNetworkProxy> listOfProxies = QNetworkProxyFactory::systemProxyForQuery(npq);
    if(listOfProxies.count()!=0)
        if(listOfProxies.at(0).type() != QNetworkProxy::NoProxy)
            nam_->setProxy(listOfProxies.at(0));

    QNetworkRequest request(url_);
    // Follow redirects (301, 302, 307, 308), except from HTTPS to HTTP.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    // Some sites refuse requests without a browser-like user agent.
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("LCDHost (+https://github.com/LokLakh-s/LCDHost-Revival)"));
    request.setRawHeader("Accept", "application/rss+xml, application/atom+xml, application/xml;q=0.9, text/xml;q=0.9, */*;q=0.1");
    reply_ = nam_->get(request);
}

void LH_RSSFeed::finished( QNetworkReply* reply )
{
    if (!reply)
        return;
    reply->deleteLater();
    if (reply != reply_)
        return; // an earlier request, replaced by a newer one
    reply_ = nullptr;

    if (reply->error() != QNetworkReply::NoError)
    {
        if (reply->error() != QNetworkReply::OperationCanceledError)
            fail(reply->errorString());
        return;
    }
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 200)
    {
        fail(QString("HTTP %1").arg(status));
        return;
    }

    QString error;
    const QList<RSSItem> items = parseRssFeed(reply->readAll(), reply->url(), &error);
    if (!error.isEmpty())
        fail(error);
    else if (items.isEmpty())
        fail("the feed has no items");
    else
        setItems(items);
}

void LH_RSSFeed::setItems(const QList<RSSItem> &items)
{
    failed_ = false;
    items_ = items;
    if (nowshowing_ < 0 || nowshowing_ >= items_.size())
        nowshowing_ = 0;
    switchwait_ = 0;
    emit changed();
    emit finished();
}

// Logs the failure; with no items to show yet, shows it in place of a
// headline, so that the layout does not stay on "Loading" forever.
void LH_RSSFeed::fail(const QString &reason)
{
    qWarning() << "LH_RSSFeed:" << url_.toString() << reason;
    if (!items_.isEmpty() && !failed_)
        return;
    RSSItem item;
    item.title = QString("RSS feed unavailable: %1").arg(reason);
    failed_ = true;
    items_ = QList<RSSItem>() << item;
    nowshowing_ = 0;
    switchwait_ = 0;
    emit changed();
    emit finished();
}



QHash<QString, LH_RSSFeed* >* rssFeeds = NULL;

