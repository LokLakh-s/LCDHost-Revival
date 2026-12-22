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

#include "LH_RSSParser.h"

#include <QXmlStreamReader>

static const QString atomNs = QStringLiteral("http://www.w3.org/2005/Atom");
static const QString mediaNs = QStringLiteral("http://search.yahoo.com/mrss/");
static const QString rdfNs = QStringLiteral("http://www.w3.org/1999/02/22-rdf-syntax-ns#");

static QString readText(QXmlStreamReader &xml)
{
    return xml.readElementText(QXmlStreamReader::IncludeChildElements).trimmed();
}

// Atom <author><name>...</name><email>...</email></author>: the name only.
static QString readAtomAuthor(QXmlStreamReader &xml)
{
    QString name;
    while (xml.readNextStartElement())
    {
        if (xml.name() == QLatin1String("name"))
            name = readText(xml);
        else
            xml.skipCurrentElement();
    }
    return name;
}

static void readThumbnail(QXmlStreamReader &xml, RSSThumbnail &thumbnail)
{
    const QXmlStreamAttributes attributes = xml.attributes();
    thumbnail.url = attributes.value(QLatin1String("url")).toString();
    thumbnail.width = attributes.value(QLatin1String("width")).toInt();
    thumbnail.height = attributes.value(QLatin1String("height")).toInt();
    const QString text = readText(xml);
    if (thumbnail.url.isEmpty())
        thumbnail.url = text;
}

static QString resolve(const QUrl &base, const QString &link)
{
    if (link.isEmpty())
        return link;
    return base.resolved(QUrl(link)).toString();
}

// Reads an <item> or <entry> up to its end tag. Each child element is read
// whole, so the elements nested in them (the <title> and <link> of an
// <image>, of an Atom <source>...) never replace those of the item.
static RSSItem readItem(QXmlStreamReader &xml, const QUrl &base)
{
    RSSItem item;
    item.link = xml.attributes().value(rdfNs, QLatin1String("about")).toString();

    while (xml.readNextStartElement())
    {
        const QStringView name = xml.name();
        const QStringView ns = xml.namespaceUri();
        const QXmlStreamAttributes attributes = xml.attributes();

        if (name == QLatin1String("title"))
            item.title = readText(xml);
        else if (name == QLatin1String("link") && attributes.hasAttribute(QLatin1String("href")))
        {
            // Atom: <link rel="alternate" href="..."/> is the web page of the
            // entry; other relations (self, enclosure...) are not.
            const QStringView rel = attributes.value(QLatin1String("rel"));
            if (rel.isEmpty() || rel == QLatin1String("alternate"))
                item.link = attributes.value(QLatin1String("href")).toString();
            xml.skipCurrentElement();
        }
        else if (name == QLatin1String("link"))
            item.link = readText(xml);
        else if (name == QLatin1String("description") || name == QLatin1String("summary"))
            item.description = readText(xml);
        else if (name == QLatin1String("encoded") || (name == QLatin1String("content") && ns == atomNs))
        {
            // The full content: used when there is no description or summary.
            const QString text = readText(xml);
            if (item.description.isEmpty())
                item.description = text;
        }
        else if (name == QLatin1String("author") && ns == atomNs)
            item.author = readAtomAuthor(xml);
        else if (name == QLatin1String("author") || name == QLatin1String("creator"))
            item.author = readText(xml);
        else if (name == QLatin1String("pubDate") || name == QLatin1String("published"))
            item.pubDate = readText(xml);
        else if (name == QLatin1String("updated") || name == QLatin1String("date"))
        {
            const QString text = readText(xml);
            if (item.pubDate.isEmpty())
                item.pubDate = text;
        }
        else if (name == QLatin1String("thumbnail"))
            readThumbnail(xml, item.thumbnail);
        else if (item.thumbnail.url.isEmpty()
                 && (name == QLatin1String("enclosure") || (name == QLatin1String("content") && ns == mediaNs))
                 && (attributes.value(QLatin1String("type")).startsWith(QLatin1String("image/"))
                     || attributes.value(QLatin1String("medium")) == QLatin1String("image")))
            readThumbnail(xml, item.thumbnail);
        else if (name == QLatin1String("image"))
        {
            // Not standard in an item, but some feeds put the RSS channel
            // <image> there: <image><url>...</url>...</image>.
            while (xml.readNextStartElement())
            {
                if (xml.name() == QLatin1String("url") && item.thumbnail.url.isEmpty())
                    item.thumbnail.url = readText(xml);
                else
                    xml.skipCurrentElement();
            }
        }
        else
            xml.skipCurrentElement();
    }

    item.link = resolve(base, item.link);
    item.thumbnail.url = resolve(base, item.thumbnail.url);
    return item;
}

QList<RSSItem> parseRssFeed(const QByteArray &data, const QUrl &base, QString *error)
{
    QList<RSSItem> items;
    QXmlStreamReader xml(data);
    bool isFeed = false;

    while (!xml.atEnd())
    {
        xml.readNext();
        if (!xml.isStartElement())
            continue;

        const QStringView name = xml.name();
        if (!isFeed)
        {
            // The root element: <rss>, Atom <feed> or RSS 1.0 <rdf:RDF>.
            isFeed = name == QLatin1String("rss") || name == QLatin1String("RDF")
                    || (name == QLatin1String("feed") && xml.namespaceUri() == atomNs);
            if (!isFeed)
                break;
        }
        else if (name == QLatin1String("item") || name == QLatin1String("entry"))
        {
            const RSSItem item = readItem(xml, base);
            if (!xml.hasError())
                items << item;
        }
    }

    if (error)
    {
        error->clear();
        if (!isFeed)
            *error = xml.hasError() ? xml.errorString() : QStringLiteral("not an RSS or Atom feed");
        else if (xml.hasError() && items.isEmpty())
            *error = QStringLiteral("line %1: %2").arg(xml.lineNumber()).arg(xml.errorString());
    }
    return items;
}
