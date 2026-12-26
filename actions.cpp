#include "files.h"
#include <KAbstractFileItemActionPlugin>
#include <KFileItemListProperties>
#include <KPluginFactory>
#include <QAction>
#include <QDBusPendingCallWatcher>
#include <QMessageBox>

class DriveSyncActions final : public KAbstractFileItemActionPlugin
{
    Q_OBJECT
public:
    explicit DriveSyncActions(QObject *parent) : KAbstractFileItemActionPlugin(parent) {}

    QList<QAction *> actions(const KFileItemListProperties &items, QWidget *parent) override
    {
        const auto urls = items.urlList();
        if (urls.size() != 1) return {};
        const auto path = Files::localPath(urls.first());
        if (path.isEmpty()) return {};

        // KIO builds this menu synchronously. Bound the wait for a busy service.
        const auto reply = QDBusConnection::sessionBus().call(Files::request("GetSyncRoots"), QDBus::Block, 100);
        const auto root = Files::rootFor(path, reply.arguments().value(1).toStringList());
        if (root.isEmpty()) return {};

        const auto action = [parent, root](QString text, QString icon, QString command) {
            auto item = new QAction(QIcon::fromTheme(icon), text, parent);
            connect(item, &QAction::triggered, item, [root, command] {
                auto msg = Files::request("OpenRoot");
                msg << root << command;
                auto call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg));
                connect(call, &QDBusPendingCallWatcher::finished, call, [call] {
                    call->deleteLater();
                    if (call->isError()) QMessageBox::warning(nullptr, "DriveSync", call->error().message());
                });
            });
            return item;
        };
        return {action(tr("Open in DriveSync"), "folder-sync", "open"),
                action(tr("Show problems in DriveSync"), "dialog-warning", "problems")};
    }
};

K_PLUGIN_CLASS_WITH_JSON(DriveSyncActions, "actions.json")
#include "actions.moc"
