// This optional module is built against the matching Dolphin source release.
#include <kitemviews/kfileitemmodel.h>
#include <QApplication>
#include <QIcon>
#include <QTimer>
#include <QWidget>

class DriveSyncFolders final : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.rtosta.DriveSync.DolphinFolders")
    QVariantMap icons;
    QHash<KFileItemModel *, QHash<QString, QString>> originals;
    QTimer timer;

public:
    DriveSyncFolders()
    {
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, this, &DriveSyncFolders::refresh);
    }

    Q_INVOKABLE void updateFolders(const QVariantMap &mapping)
    {
        icons = mapping;
        schedule();
    }

    Q_INVOKABLE void schedule()
    {
        if (!timer.isActive()) timer.start(0);
    }

private:
    void refresh()
    {
        for (auto window : QApplication::topLevelWidgets()) {
            for (auto model : window->findChildren<KFileItemModel *>()) {
                if (!originals.contains(model)) {
                    originals.insert(model, {});
                    connect(model, &QObject::destroyed, this, [this, model] { originals.remove(model); });
                    connect(model, &KFileItemModel::itemsChanged, this,
                            [this](const KItemRangeList &, const QSet<QByteArray> &roles) {
                        if (roles.contains("iconName")) schedule();
                    });
                    connect(model, &KFileItemModel::itemsInserted, this, &DriveSyncFolders::schedule);
                }
                auto &saved = originals[model];
                auto paths = icons.keys() + saved.keys();
                paths.removeDuplicates();
                for (const auto &path : paths) {
                    const int row = model->index(QUrl::fromLocalFile(path));
                    if (row < 0) {
                        saved.remove(path);
                        continue;
                    }
                    const auto current = model->data(row).value("iconName").toString();
                    const auto target = icons.value(path).toString();
                    if (current == target) continue;
                    QString replacement;
                    if (saved.contains(path) && current.startsWith("drivesync-folder-")) {
                        replacement = target.isEmpty() ? saved.take(path) : target;
                    } else {
                        saved.remove(path);
                        if (target.isEmpty() || (current != "folder" && current != "inode-directory")) continue;
                        saved.insert(path, current);
                        replacement = target;
                    }
                    SmallHash changes;
                    changes.insert("iconName", replacement);
                    model->setData(row, changes);
                }
            }
        }
    }
};

#include "folders.moc"
