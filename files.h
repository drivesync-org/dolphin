#pragma once
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QUrl>

namespace Files {
inline const QString service = QStringLiteral("com.rtosta.DriveSync.Desktop");
inline const QString object = QStringLiteral("/com/rtosta/DriveSync/Files");
inline const QString interface = QStringLiteral("com.rtosta.DriveSync.Files1");

inline QDBusMessage request(const QString &method)
{
    auto msg = QDBusMessage::createMethodCall(service, object, interface, method);
    msg.setAutoStartService(false);
    return msg;
}

inline QString localPath(const QUrl &url)
{
    if (!url.isLocalFile() || !url.host().isEmpty())
        return {};
    const auto path = url.toLocalFile();
    return path.startsWith('/') ? QDir::cleanPath(path) : QString();
}

inline QString rootFor(const QString &path, const QStringList &roots)
{
    QString best;
    for (const auto &root : roots) {
        if (root.size() > best.size() && (path == root || path.startsWith(root == "/" ? root : root + '/')))
            best = root;
    }
    return best;
}
}
