// Drives the real window with mouse and keyboard on a copy of the saves. Run it through ui.sh, which makes the copy.
//   ui-test <folder for screenshots>
#include "editor.h"
#include "gamedata.h"
#include "nonetwork.h"
#include "savefile.h"

#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QFile>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTest>

using namespace Qt::StringLiterals;

class UiTest : public QObject
{
    Q_OBJECT

public:
    QString shots;

private:
    NoNetworkFactory m_noNetwork;
    QQmlApplicationEngine *m_engine = nullptr;
    QQuickWindow *m_window = nullptr;
    Editor *m_editor = nullptr;

    static QQuickItem *find(QQuickItem *root, const QString &text, const char *type)
    {
        if (!root->isVisible() || root->opacity() == 0) {
            return nullptr;
        }
        // Later items are drawn on top, so dialogs are found first
        const QList<QQuickItem *> children = root->childItems();
        for (auto it = children.rbegin(); it != children.rend(); ++it) {
            if (QQuickItem *found = find(*it, text, type)) {
                return found;
            }
        }
        const bool named = root->property("text").toString() == text || root->property("placeholderText").toString() == text;
        return named && root->inherits(type) && root->width() > 0 ? root : nullptr;
    }

    QQuickItem *item(const QString &text, const char *type = "QQuickAbstractButton")
    {
        QQuickItem *found = nullptr;
        [&] {
            QTRY_VERIFY2_WITH_TIMEOUT((found = find(m_window->contentItem(), text, type)), qPrintable(u"not on screen: "_s + text), 3000);
        }();
        return found;
    }

    void clickItem(QQuickItem *target)
    {
        QVERIFY(target);
        QTest::mouseClick(m_window, Qt::LeftButton, {}, target->mapToScene(QPointF(target->width() / 2, target->height() / 2)).toPoint());
        QTest::qWait(350);
    }

    void click(const QString &text) { clickItem(item(text)); }

    // The button or switch in the row with this title
    void clickInRow(const QString &title, const char *type)
    {
        QQuickItem *row = item(title, "QQuickItemDelegate");
        QVERIFY(row);
        QQuickItem *control = nullptr;
        const std::function<void(QQuickItem *)> look = [&](QQuickItem *parent) {
            for (QQuickItem *child : parent->childItems()) {
                if (child->isVisible() && child->inherits(type)) {
                    control = child;
                }
                look(child);
            }
        };
        look(row);
        clickItem(control);
    }

    void write(const QString &text)
    {
        for (const QChar c : text) {
            QTest::keyClick(m_window, c.toLatin1());
        }
    }

    void type(const QString &field, const QString &text)
    {
        QQuickItem *target = item(field, "QQuickTextField");
        clickItem(target);
        QTest::keySequence(m_window, QKeySequence::SelectAll);
        write(text);
        QTest::keyClick(m_window, Qt::Key_Return);
        QTest::qWait(400);
    }

    void shot(const QString &name)
    {
        QTest::qWait(250);
        QVERIFY(m_window->grabWindow().save(shots + u'/' + name + u".png"_s));
    }

    Engine::Json disk(int slot) { return SaveFile::parse(SaveFile::unpack(SaveFile::read(SaveFile::slotPath(slot)))); }

private Q_SLOTS:
    void initTestCase()
    {
        m_engine = new QQmlApplicationEngine(this);
        m_engine->setNetworkAccessManagerFactory(&m_noNetwork);
        KLocalization::setupLocalizedContext(m_engine);
        m_engine->loadFromModule("io.github.mstandish.silkedit", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().first());
        QVERIFY(m_window);
        m_editor = m_engine->singletonInstance<Editor *>("io.github.mstandish.silkedit", "Editor");
        QVERIFY(m_editor);
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
        QTest::qWait(500);
        QCOMPARE(m_editor->slot(), 1);
    }

    // Errors in the app's own QML fail the test
    void init() { QTest::failOnWarning(QRegularExpression(u"silkedit/.*(Error|Binding loop|undefined|non-existent)"_s)); }

    void overview()
    {
        shot(u"overview"_s);
        QVERIFY(!m_editor->modified());
    }

    void cheats()
    {
        click(u"Cheats"_s);
        shot(u"cheats"_s);
        type(u"Search cheats"_s, u"needle upgrades"_s);
        QCOMPARE(m_editor->cheats()->count(), 1);
        clickInRow(u"All Needle Upgrades"_s, "QQuickButton");
        QCOMPARE(m_editor->summary()[u"nailUpgrades"_s].toInt(), 4);
        QVERIFY(m_editor->modified());
        // Not on disk until it is saved
        QVERIFY(disk(1)["playerData"]["nailUpgrades"] != 4);

        type(u"Search cheats"_s, u"fly mode"_s);
        clickInRow(u"Fly Mode"_s, "QQuickSwitch");
        QCOMPARE(m_editor->changes()->count(), 2);
        shot(u"cheats-applied"_s);
        QTest::keySequence(m_window, QKeySequence::Undo);
        QTest::qWait(200);
        QCOMPARE(m_editor->changes()->count(), 1);
        m_editor->setCheatFilter({});
    }

    void travel()
    {
        click(u"Travel"_s);
        shot(u"travel"_s);
        type(u"Search spawn points"_s, u"abyss.north"_s);
        clickInRow(u"North"_s, "QQuickButton");
        if (find(m_window->contentItem(), u"Travel Anyway"_s, "QQuickAbstractButton")) {
            click(u"Travel Anyway"_s);
        }
        QCOMPARE(m_editor->zones()->data(m_editor->zones()->index(0), RowModel::RowRole).toMap()[u"current"_s].toBool(), true);
        m_editor->setZoneFilter({});
    }

    void tools()
    {
        click(u"Always-Active Tools"_s);
        shot(u"tools"_s);
        const auto active = [&] {
            const std::vector<std::string> tools = m_editor->raw() ? Engine::activeTools(Engine::Json::parse(m_editor->rawText({}).toStdString())) : std::vector<std::string>();
            return std::ranges::find(tools, "Compass") != tools.end();
        };
        const bool before = active();
        clickItem(item(u"Compass"_s, "QQuickSwitchDelegate"));
        QCOMPARE(active(), !before);
    }

    void journal()
    {
        click(u"Enemy Journal"_s);
        shot(u"journal"_s);
        click(u"Complete\u2026"_s);
        shot(u"journal-complete"_s);
        click(u"Include enemies that do not respawn, such as bosses"_s);
        click(u"Add enemies not encountered yet"_s);
        click(u"Complete"_s);
        QCOMPARE(m_editor->journalSummary()[u"complete"_s], m_editor->journalSummary()[u"total"_s]);
    }

    void allValues()
    {
        click(u"All Values"_s);
        shot(u"raw"_s);
        type(u"Search names in the whole save"_s, u"TempGeoStore"_s);
        clickItem(item(u"TempGeoStore"_s, "QQuickItemDelegate"));
        shot(u"raw-edit"_s);
        write(u"abc"_s);
        QTest::keyClick(m_window, Qt::Key_Return);
        QTest::qWait(200);
        QCOMPARE(m_editor->rawText(u"/playerData/TempGeoStore"_s), u"0"_s);
        shot(u"raw-error"_s);
        QTest::keySequence(m_window, QKeySequence::SelectAll);
        write(u"123"_s);
        click(u"Change"_s);
        QCOMPARE(m_editor->rawText(u"/playerData/TempGeoStore"_s), u"123"_s);
        m_editor->setRawPath(u"/playerData/Tools/savedData/0"_s);
        shot(u"raw-nested"_s);
    }

    void saving()
    {
        click(u"Unsaved Changes"_s);
        shot(u"changes"_s);
        const QByteArray original = SaveFile::read(SaveFile::slotPath(1));
        QTest::keySequence(m_window, QKeySequence::Save);
        QTest::qWait(400);
        // On a machine where the game is running, the app asks first
        if (find(m_window->contentItem(), u"Save Anyway"_s, "QQuickAbstractButton")) {
            click(u"Save Anyway"_s);
        }
        QVERIFY(!m_editor->modified());
        const Engine::Json saved = disk(1);
        QVERIFY(saved["playerData"]["nailUpgrades"] == 4);
        QVERIFY(saved["playerData"]["TempGeoStore"] == 123);
        QVERIFY(saved["playerData"]["infiniteAirJump"] == false);
        // The backup holds the file as it was
        const QList<SaveFile::Backup> backups = SaveFile::backups(1);
        QCOMPARE(backups.size(), 1);
        QCOMPARE(SaveFile::read(backups.first().path), original);
        shot(u"no-changes"_s);
    }

    void changedOnDisk()
    {
        const QByteArray mine = SaveFile::read(SaveFile::slotPath(1));
        SaveFile::write(SaveFile::slotPath(1), SaveFile::read(SaveFile::slotPath(2)));
        m_editor->setNumber(u"geo"_s, 5);
        QTest::keySequence(m_window, QKeySequence::Save);
        QTest::qWait(400);
        shot(u"risk"_s);
        QVERIFY(m_editor->modified());
        click(u"Cancel"_s);
        QVERIFY(m_editor->modified());
        // Unsaved changes are never dropped, but an untouched save follows the file
        m_editor->reloadIfChanged();
        QVERIFY(m_editor->modified());
        m_editor->undo();
        m_editor->reloadIfChanged();
        QCOMPARE(m_editor->rawText({}), QString::fromStdString(disk(2).dump(2)));
        SaveFile::write(SaveFile::slotPath(1), mine);
        m_editor->reloadIfChanged();
        QVERIFY(!m_editor->modified());
        QCOMPARE(m_editor->summary()[u"nailUpgrades"_s].toInt(), 4);
    }

    void backups()
    {
        click(u"Backups"_s);
        shot(u"backups"_s);
        clickInRow(u"Backup 0"_s, "QQuickButton");
        QVERIFY(m_editor->summary()[u"nailUpgrades"_s].toInt() != 4);
        QVERIFY(m_editor->modified());
        for (int i = 0; i < 7; ++i) {
            SaveFile::backup(1);
        }
        SaveFile::backup(1, u"kept"_s);
        const QList<SaveFile::Backup> all = SaveFile::backups(1);
        QCOMPARE(all.size(), 6);
        QVERIFY(std::ranges::any_of(all, [](const auto &b) { return b.name == u"7"_s; }));
        QVERIFY(std::ranges::none_of(all, [](const auto &b) { return b.name == u"2"_s; }));
    }

    void unsavedPrompt()
    {
        QVERIFY(m_editor->modified());
        m_window->close();
        QTest::qWait(400);
        QVERIFY(m_window->isVisible());
        shot(u"unsaved"_s);
        click(u"Cancel"_s);
        QVERIFY(m_editor->modified());
        m_editor->revert();
    }

    // A save can come from someone else. Markup in it must not make the app contact a server.
    void markupInSave()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        int connections = 0;
        connect(&server, &QTcpServer::newConnection, this, [&] { ++connections; });
        const QString markup = u"<b>x</b><img src=\"http://127.0.0.1:%1/x.png\">"_s.arg(server.serverPort());
        for (const QString &key : {u"version"_s, u"date"_s, u"respawnScene"_s, u"respawnMarkerName"_s}) {
            QCOMPARE(m_editor->setRawText(u"/playerData/"_s + key, markup), QString());
        }
        QCOMPARE(m_editor->setRawText(u"/playerData/Tools/savedData/0/Name"_s, markup), QString());
        for (const QString &page : {u"Overview"_s, u"Unsaved Changes"_s, u"All Values"_s}) {
            click(page);
            QTest::qWait(300);
            QVERIFY2(connections == 0, qPrintable(page));
        }
        m_editor->setRawPath(u"/playerData/Tools/savedData"_s);
        QTest::qWait(300);
        m_editor->setRawPath(u"/playerData/Tools/savedData/0"_s);
        QTest::qWait(300);
        shot(u"markup"_s);
        QCOMPARE(connections, 0);
        m_editor->revert();
        click(u"Backups"_s);
    }

    void narrow()
    {
        m_window->resize(400, 720);
        QTest::qWait(500);
        shot(u"narrow"_s);
    }

    void damagedSave()
    {
        SaveFile::write(SaveFile::slotPath(1), SaveFile::read(SaveFile::slotPath(1)).first(5000));
        m_editor->open(1);
        QVERIFY(!m_editor->loaded());
        QVERIFY(!m_editor->loadError().isEmpty());
        shot(u"damaged"_s);
        clickInRow(u"kept"_s, "QQuickButton");
        QVERIFY(m_editor->loaded());
        QVERIFY(m_editor->modified());
        QCOMPARE(m_editor->saveRisk(), SaveFile::gameRunning() ? u"running"_s : QString());
        QVERIFY(m_editor->save());
        QVERIFY(!m_editor->modified());
        QVERIFY(disk(1)["playerData"]["nailUpgrades"] == 4);
        m_editor->open(2);
        QVERIFY(m_editor->loaded());
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("silkedit-kde");
    QQuickStyle::setStyle(u"org.kde.desktop"_s);
    loadGameData();
    UiTest test;
    test.shots = QString::fromLocal8Bit(argv[1]);
    return QTest::qExec(&test, {app.arguments().first()});
}

#include "ui-test.moc"
