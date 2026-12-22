/*
  Copyright (c) 2009-2016 Johan Lindh <johan@linkdata.se>
  Copyright (c) 2026 The LCDHost Revival contributors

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

#ifndef LH_RSSPARSER_H
#define LH_RSSPARSER_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QUrl>

struct RSSThumbnail
{
    QString url;
    int width = 0;
    int height = 0;
};

struct RSSItem
{
    QString title;
    QString link;
    QString description;
    QString author;
    QString pubDate;
    RSSThumbnail thumbnail;
};

// Reads the items of an RSS 2.0, RSS 1.0 (RDF) or Atom feed. Links and
// thumbnails are resolved against base, the address the feed came from.
// Returns the items found; error is set when the document is not a feed or
// is broken before its first item.
QList<RSSItem> parseRssFeed(const QByteArray &data, const QUrl &base, QString *error = nullptr);

#endif // LH_RSSPARSER_H
