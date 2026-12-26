#include "files.h"
#include <QCoreApplication>
#include <QPluginLoader>
#include <KOverlayIconPlugin>
#include <QDBusArgument>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QFileInfo>
#include <QIcon>
#include <QMimeDatabase>
#include <QSet>
#include <QTimer>

static QStringList emblem(const QString &path, const QString &state, const QString &availability = {}, bool root = false)
{
    if (state == "attention" || state == "conflict") return {"emblem-error"};
    if (state == "pending") return {"emblem-warning"};
    // Files1 also reports web links as remote-only. Their MIME icon already
    // denotes navigation, and opening them does not download file contents.
    if (!root && availability == "remote-only") {
        static const QSet<QString> links = {
            "dspaper", "dspapert", "dsdbxdoc", "dsweb",
            "dsgdoc", "dsgdraw", "dsgform", "dsgslides", "dsgsheet"
        };
        if (links.contains(QFileInfo(path).suffix().toLower())) return {};
    }
    if (state == "syncing") {
        if (availability == "remote-only") return {"emblem-drivesync-download"};
        return {"emblem-drivesync-syncing"};
    }
    if (state == "checking") return {"emblem-information"};
    if (availability == "remote-only") {
        // Never open an on-demand file to detect its type.
        const auto mime = QMimeDatabase().mimeTypeForFile(path, QMimeDatabase::MatchExtension);
        const auto icon = mime.iconName();
        if (icon.startsWith("com.rtosta.DriveSync-cloud-") && QIcon::hasThemeIcon(icon))
            return {};
        return {"emblem-drivesync-remote"};
    }
    if (state == "synced" && (root || availability == "local" || availability == "not-applicable")) return {"emblem-success"};
    return {};
}

class DriveSyncOverlay final : public KOverlayIconPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.overlayicon.drivesync")

    QDBusConnection bus = QDBusConnection::sessionBus();
    QStringList roots;
    QMap<QString, QString> states, providers;
    QHash<QString, QStringList> cache;
    QSet<QString> pending;
    QTimer timer;
    QObject *folders = nullptr;
    bool rootsReady = false;
    bool providersReady = false;
    quint64 generation = 0;
    bool busy = false;

public:
    DriveSyncOverlay()
    {
        // The model API is private. Never load the adapter into a different release.
        if (QCoreApplication::applicationName() == "dolphin" && QCoreApplication::applicationVersion() == "26.12.0") {
            QPluginLoader loader("drivesync/folders-26.12.0.so");
            folders = loader.instance();
        }
        auto watcher = new QDBusServiceWatcher(Files::service, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &DriveSyncOverlay::reload);
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, this, &DriveSyncOverlay::flush);
        bus.connect(Files::service, Files::object, Files::interface, "SyncRootsChanged", this, SLOT(reload()));
        bus.connect(Files::service, Files::object, Files::interface, "RootStatesChanged", this, SLOT(onRoots(QDBusMessage)));
        bus.connect(Files::service, Files::object, Files::interface, "RootProvidersChanged", this, SLOT(onProviders(QDBusMessage)));
        bus.connect(Files::service, Files::object, Files::interface, "FileStatesChanged", this, SLOT(onFiles(QDBusMessage)));
        reload();
    }

    QStringList getOverlays(const QUrl &url) override
    {
        const auto path = Files::localPath(url);
        if (path.isEmpty()) return {};
        if (folders && roots.contains(path)) QMetaObject::invokeMethod(folders, "schedule");
        if (!cache.contains(path)) {
            if (cache.size() >= 16384) cache.erase(cache.begin());
            cache.insert(path, lookup(path));
        }
        return cache.value(path);
    }

private:
    QStringList rootIcons(const QString &path) const
    {
        return emblem(path, states.value(path), {}, true);
    }

    void refreshFolders()
    {
        if (!folders || !rootsReady || !providersReady) return;
        QVariantMap mapping;
        for (const auto &path : roots) {
            const auto id = providers.value(path);
            if (id == "dropbox" || id == "google" || id == "onedrive") {
                const auto icon = "drivesync-folder-" + id;
                if (QIcon::hasThemeIcon(icon)) mapping.insert(path, icon);
            }
        }
        QMetaObject::invokeMethod(folders, "updateFolders", Q_ARG(QVariantMap, mapping));
    }

    QStringList lookup(const QString &path)
    {
        const auto root = Files::rootFor(path, roots);
        if (root.isEmpty()) return {};
        if (path == root) return rootIcons(path);
        pending.insert(path);
        if (!busy && !timer.isActive()) timer.start(10);
        return {};
    }

    void update(const QString &path, const QStringList &icons)
    {
        auto it = cache.find(path);
        if (it == cache.end() || it.value() == icons) return;
        it.value() = icons;
        Q_EMIT overlaysChanged(QUrl::fromLocalFile(path), icons);
    }

    template<typename Callback>
    void query(const QDBusMessage &message, Callback callback)
    {
        auto call = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, epoch = generation, callback] {
            call->deleteLater();
            if (epoch == generation) callback(call->reply().arguments());
        });
    }

    void flush()
    {
        if (busy || pending.isEmpty()) return;
        QStringList batch;
        while (!pending.isEmpty() && batch.size() < 256) {
            const auto path = *pending.begin();
            pending.remove(path);
            if (cache.contains(path)) batch.append(path);
        }
        if (batch.isEmpty()) return;
        busy = true;
        query(Files::request("GetFileStates") << batch, [this](const QVariantList &args) {
            if (args.size() == 1 && args.first().canConvert<QDBusArgument>())
                fileStates(args.first().value<QDBusArgument>());
            busy = false;
            flush();
        });
    }

private Q_SLOTS:
    void reload()
    {
        ++generation;
        pending.clear();
        busy = false;
        if (folders) QMetaObject::invokeMethod(folders, "updateFolders", Q_ARG(QVariantMap, QVariantMap()));
        rootsReady = providersReady = false;
        roots.clear();
        states.clear();
        providers.clear();
        for (const auto &path : cache.keys()) update(path, {});
        query(Files::request("GetSyncRoots"), [this](const QVariantList &args) {
            if (args.size() != 2) return;
            roots = args.value(1).toStringList();
            rootsReady = true;
            refreshFolders();
            for (const auto &path : cache.keys()) update(path, lookup(path));
        });
        query(Files::request("GetRootProviders"), [this](const QVariantList &args) {
            if (args.size() == 2) rootProviders(args.last().value<QDBusArgument>());
        });
        query(Files::request("GetRootStates"), [this](const QVariantList &args) {
            if (args.size() == 2) rootStates(args.last().value<QDBusArgument>());
        });
    }

    void onProviders(const QDBusMessage &msg) { rootProviders(msg.arguments().value(1).value<QDBusArgument>()); }
    void onRoots(const QDBusMessage &msg) { rootStates(msg.arguments().value(1).value<QDBusArgument>()); }
    void onFiles(const QDBusMessage &msg) { fileStates(msg.arguments().value(1).value<QDBusArgument>()); }

private:
    void rootProviders(const QDBusArgument &arg)
    {
        QMap<QString, QString> next;
        arg >> next;
        // An empty id is unresolved. An omitted root withdraws its logo.
        for (auto it = next.begin(); it != next.end(); ++it)
            if (it.value().isEmpty()) it.value() = providers.value(it.key());
        providers = next;
        providersReady = true;
        refreshFolders();
    }

    void rootStates(const QDBusArgument &arg)
    {
        arg >> states;
        for (const auto &root : roots) update(root, rootIcons(root));
    }

    void fileStates(const QDBusArgument &arg)
    {
        arg.beginArray();
        while (!arg.atEnd()) {
            QString path, state, availability;
            double fraction;
            arg.beginStructure();
            arg >> path >> state >> availability >> fraction;
            arg.endStructure();
            if (!roots.isEmpty() && !roots.contains(path)) update(path, emblem(path, state, availability));
        }
        arg.endArray();
    }
};

#include "overlay.moc"
