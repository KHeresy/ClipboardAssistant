#include "ClipboardAssistant.h"
#include "../Common/Version.h"
#include <QtWidgets/QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSettings>
#include <QTranslator>
#include <QLibraryInfo>
#include <QDir>

namespace {
bool notifyExistingInstance(const QString& serverName)
{
    QLocalSocket socket;
    socket.connectToServer(serverName);
    if (!socket.waitForConnected(250)) {
        return false;
    }
    socket.write("ACTIVATE\n");
    socket.waitForBytesWritten(250);
    socket.disconnectFromServer();
    return true;
}
}

int main(int argc, char *argv[])
{
    // QApplication 必須在 QSettings 之前
    QApplication app(argc, argv);
    app.setOrganizationName("Heresy");
    app.setApplicationName("ClipboardAssistant");
    app.setApplicationVersion(QStringLiteral(CLIPBOARD_ASSISTANT_VERSION_STR));

    QSettings settings("Heresy", "ClipboardAssistant");
    QString lang = settings.value("Language", "").toString();
    QLocale locale = lang.isEmpty() ? QLocale::system() : QLocale(lang);

    // 載入 Qt 標準元件翻譯 (如 QMessageBox 的 OK/Cancel)
    QTranslator qtTranslator;
    if (qtTranslator.load(locale, "qt", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&qtTranslator);
    }

    // 載入應用程式翻譯
    QTranslator appTranslator;
    QString appTransPath = QApplication::applicationDirPath() + "/translations";
    if (appTranslator.load(locale, "ClipboardAssistant", "_", appTransPath)) {
        app.installTranslator(&appTranslator);
    }

    // 載入外掛模組翻譯 (載入所有 translations 資料夾下符合當前語系的 .qm 檔)
    QDir translationsDir(appTransPath);
    QString filter = "*_" + locale.name() + ".qm";
    QStringList pluginQmFiles = translationsDir.entryList(QStringList() << filter, QDir::Files);

    for (const QString& qmFile : pluginQmFiles) {
        // 避免重複載入主程式 (雖然重複 installTranslator 也沒關係，但乾淨一點)
        if (qmFile.startsWith("ClipboardAssistant_")) continue;

        QTranslator* pluginTranslator = new QTranslator(&app);
        if (pluginTranslator->load(qmFile, translationsDir.absolutePath())) {
            app.installTranslator(pluginTranslator);
        }
    }

    const QString serverName = QStringLiteral("org.gemini.ClipboardAssistant.SingleInstance");

    // 若已有實例正在執行，通知其喚醒視窗後直接結束
    if (notifyExistingInstance(serverName)) {
        return 0;
    }

    // 清理可能因異常結束而殘留的 socket 檔案後建立 server
    QLocalServer::removeServer(serverName);
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(serverName)) {
        notifyExistingInstance(serverName);
        return 0;
    }

    ClipboardAssistant window;
    window.setWindowTitle(QObject::tr("ClipboardAssistant"));

    QObject::connect(&server, &QLocalServer::newConnection, &window, [&server, &window]() {
        while (QLocalSocket* client = server.nextPendingConnection()) {
            QObject::connect(client, &QLocalSocket::readyRead, client, [client]() {
                client->readAll();
            });
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            if (client->bytesAvailable() > 0) {
                client->readAll();
            }
            client->disconnectFromServer();
        }
        if (window.isMinimized()) {
            window.showNormal();
        } else {
            window.show();
        }
        window.raise();
        window.activateWindow();
    });

    if (!settings.value("StartMinimized", false).toBool()) {
        window.show();
    }

    return app.exec();
}
