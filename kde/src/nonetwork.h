#pragma once

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QQmlNetworkAccessManagerFactory>

// Refuses every request the UI makes. The app needs no network, and text from a save must not be able to load a remote
// image. Text.PlainText alone does not prevent that: with it set, a Kirigami.TitleSubtitle was still seen to load one.
// Set this on the engine before any QML is loaded.
class NoNetworkFactory : public QQmlNetworkAccessManagerFactory
{
    class Manager : public QNetworkAccessManager
    {
    public:
        using QNetworkAccessManager::QNetworkAccessManager;

    protected:
        QNetworkReply *createRequest(Operation operation, const QNetworkRequest &, QIODevice *) override
        {
            // A request without an address fails at once
            return QNetworkAccessManager::createRequest(operation, QNetworkRequest(), nullptr);
        }
    };

public:
    QNetworkAccessManager *create(QObject *parent) override { return new Manager(parent); }
};
