/*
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

#include <QtTest>

#include "LH_RSSParser.h"

class TestRss : public QObject
{
    Q_OBJECT

    const QUrl base{QStringLiteral("https://example.org/news/feed.xml")};

private slots:
    void rss2();
    void rss2NestedImage();
    void rss1();
    void atom();
    void notAFeed();
    void brokenAfterItems();
    void brokenBeforeItems();
};

void TestRss::rss2()
{
    const QByteArray feed = R"(<?xml version="1.0" encoding="UTF-8"?>
<rss version="2.0" xmlns:media="http://search.yahoo.com/mrss/" xmlns:dc="http://purl.org/dc/elements/1.1/">
  <channel>
    <title>Channel title</title>
    <link>https://example.org/</link>
    <image><url>https://example.org/logo.png</url><title>Logo</title></image>
    <item>
      <title><![CDATA[First &amp; foremost]]></title>
      <link>/news/1</link>
      <description>Text with &lt;b&gt;HTML&lt;/b&gt;</description>
      <dc:creator>Someone</dc:creator>
      <pubDate>Mon, 21 Dec 2026 10:00:00 GMT</pubDate>
      <media:thumbnail url="thumbs/1.jpg" width="64" height="48"/>
    </item>
    <item>
      <title>Second</title>
      <link>https://example.org/news/2</link>
      <enclosure url="https://example.org/2.png" type="image/png" length="1"/>
    </item>
  </channel>
</rss>)";
    QString error;
    const QList<RSSItem> items = parseRssFeed(feed, base, &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0].title, QStringLiteral("First &amp; foremost"));
    QCOMPARE(items[0].link, QStringLiteral("https://example.org/news/1"));
    QCOMPARE(items[0].description, QStringLiteral("Text with <b>HTML</b>"));
    QCOMPARE(items[0].author, QStringLiteral("Someone"));
    QCOMPARE(items[0].pubDate, QStringLiteral("Mon, 21 Dec 2026 10:00:00 GMT"));
    QCOMPARE(items[0].thumbnail.url, QStringLiteral("https://example.org/news/thumbs/1.jpg"));
    QCOMPARE(items[0].thumbnail.width, 64);
    QCOMPARE(items[0].thumbnail.height, 48);
    QCOMPARE(items[1].thumbnail.url, QStringLiteral("https://example.org/2.png"));
}

// The structure of a GalNet news feed: the full content in
// <content:encoded>, and an <image> with its own <title> and <link> in each
// item.
void TestRss::rss2NestedImage()
{
    const QByteArray feed = R"(<?xml version="1.0" encoding="UTF-8"?>
<rss version="2.0" xmlns:content="http://purl.org/rss/1.0/modules/content/">
  <channel>
    <title>News</title>
    <item>
      <title>Item title</title>
      <link>https://example.org/?guid=1</link>
      <guid isPermaLink="false">1</guid>
      <description><![CDATA[Short text.]]></description>
      <content:encoded><![CDATA[<p>Long text.</p>]]></content:encoded>
      <image>
        <url>https://example.org/image.png</url>
        <link>https://example.org/other</link>
        <title>Image title</title>
      </image>
    </item>
  </channel>
</rss>)";
    const QList<RSSItem> items = parseRssFeed(feed, base);
    QCOMPARE(items.size(), 1);
    QCOMPARE(items[0].title, QStringLiteral("Item title"));
    QCOMPARE(items[0].link, QStringLiteral("https://example.org/?guid=1"));
    QCOMPARE(items[0].description, QStringLiteral("Short text."));
    QCOMPARE(items[0].thumbnail.url, QStringLiteral("https://example.org/image.png"));
}

void TestRss::rss1()
{
    const QByteArray feed = R"(<?xml version="1.0"?>
<rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#" xmlns="http://purl.org/rss/1.0/" xmlns:dc="http://purl.org/dc/elements/1.1/">
  <channel rdf:about="https://example.org/">
    <title>RDF channel</title>
    <items><rdf:Seq><rdf:li rdf:resource="https://example.org/a"/></rdf:Seq></items>
  </channel>
  <item rdf:about="https://example.org/a">
    <title>RDF item</title>
    <dc:date>2026-12-21T10:00:00Z</dc:date>
  </item>
</rdf:RDF>)";
    const QList<RSSItem> items = parseRssFeed(feed, base);
    QCOMPARE(items.size(), 1);
    QCOMPARE(items[0].title, QStringLiteral("RDF item"));
    QCOMPARE(items[0].link, QStringLiteral("https://example.org/a"));
    QCOMPARE(items[0].pubDate, QStringLiteral("2026-12-21T10:00:00Z"));
}

void TestRss::atom()
{
    const QByteArray feed = R"(<?xml version="1.0" encoding="utf-8"?>
<feed xmlns="http://www.w3.org/2005/Atom" xmlns:media="http://search.yahoo.com/mrss/">
  <title>Atom feed</title>
  <link rel="self" href="https://example.org/atom.xml"/>
  <entry>
    <title type="html">Atom entry</title>
    <link rel="self" href="https://example.org/self"/>
    <link rel="alternate" type="text/html" href="entries/1"/>
    <author><name>Writer</name><email>writer@example.org</email></author>
    <updated>2026-12-21T11:00:00Z</updated>
    <published>2026-12-20T09:00:00Z</published>
    <summary>Summary</summary>
    <content type="html">Content</content>
    <source><title>Other feed</title></source>
    <media:group><media:thumbnail url="https://example.org/t.jpg" width="120" height="90"/></media:group>
  </entry>
  <entry>
    <title>Second entry</title>
    <link href="https://example.org/entries/2"/>
    <content type="html">Only content</content>
    <updated>2026-12-21T12:00:00Z</updated>
  </entry>
</feed>)";
    QString error;
    const QList<RSSItem> items = parseRssFeed(feed, base, &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0].title, QStringLiteral("Atom entry"));
    QCOMPARE(items[0].link, QStringLiteral("https://example.org/news/entries/1"));
    QCOMPARE(items[0].author, QStringLiteral("Writer"));
    QCOMPARE(items[0].pubDate, QStringLiteral("2026-12-20T09:00:00Z"));
    QCOMPARE(items[0].description, QStringLiteral("Summary"));
    QCOMPARE(items[1].link, QStringLiteral("https://example.org/entries/2"));
    QCOMPARE(items[1].description, QStringLiteral("Only content"));
    QCOMPARE(items[1].pubDate, QStringLiteral("2026-12-21T12:00:00Z"));
}

void TestRss::notAFeed()
{
    QString error;
    QVERIFY(parseRssFeed("<!DOCTYPE html><html><body>Hello</body></html>", base, &error).isEmpty());
    QVERIFY(!error.isEmpty());
    QVERIFY(parseRssFeed("<html><head><title>x</title></head></html>", base, &error).isEmpty());
    QCOMPARE(error, QStringLiteral("not an RSS or Atom feed"));
}

// Items read before an error are kept, without an error message.
void TestRss::brokenAfterItems()
{
    QString error;
    const QList<RSSItem> items = parseRssFeed(
                "<rss><channel><item><title>Kept</title></item><item><title>Cut", base, &error);
    QCOMPARE(items.size(), 1);
    QCOMPARE(items[0].title, QStringLiteral("Kept"));
    QVERIFY(error.isEmpty());
}

void TestRss::brokenBeforeItems()
{
    QString error;
    QVERIFY(parseRssFeed("<rss><channel><item><title>A</titl></item></channel></rss>", base, &error).isEmpty());
    QVERIFY(!error.isEmpty());
}

QTEST_APPLESS_MAIN(TestRss)
#include "tst_rss.moc"
