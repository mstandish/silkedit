#include "config.h"
#include "gamedata.h"
#include "nonetwork.h"

#include <KAboutData>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    KIconTheme::initTheme();
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("silkedit-kde");
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s);
    }

    KAboutData about(u"silkedit-kde"_s,
                     i18n("Silkedit"),
                     QStringLiteral(SILKEDIT_VERSION),
                     i18n("Edit Hollow Knight: Silksong saves"),
                     KAboutLicense::GPL_V3,
                     i18n("(c) 2025-2026 The Silkedit authors"),
                     i18n("Enemy locations and images come from the Hollow Knight Wiki. The location text is available under CC BY-SA 3.0, and the images "
                          "show artwork that is the property of Team Cherry. Silkedit is not affiliated with Team Cherry or the wiki."),
                     u"https://github.com/mstandish/silkedit"_s);
    about.addAuthor(i18n("Andrew Khoury"), i18n("Original silkedit command and game data"));
    about.setBugAddress("https://github.com/mstandish/silkedit/issues");
    about.setDesktopFileName(u"io.github.mstandish.silkedit"_s);
    about.setProgramLogo(QIcon(u":/icon.svg"_s));
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(u"io.github.mstandish.silkedit"_s, QIcon(u":/icon.svg"_s)));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    parser.process(app);
    about.processCommandLine(&parser);

    loadGameData();

    NoNetworkFactory noNetwork;
    QQmlApplicationEngine engine;
    engine.setNetworkAccessManagerFactory(&noNetwork);
    KLocalization::setupLocalizedContext(&engine);
    engine.loadFromModule("io.github.mstandish.silkedit", "Main");
    return engine.rootObjects().isEmpty() ? 1 : QApplication::exec();
}
