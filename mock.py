import subprocess
import sys
import tempfile
import os

import dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
interface = 'com.rtosta.DriveSync.Files1'
sandbox = tempfile.TemporaryDirectory()
root = sandbox.name + '/Drive Sync'
os.mkdir(root)


class Files(dbus.service.Object):
    shared = True
    observed = set()

    @dbus.service.method(interface, out_signature='tas')
    def GetSyncRoots(self):
        return (1, [root]) if self.shared else (2, [])

    @dbus.service.method(interface, out_signature='ta{ss}')
    def GetRootStates(self):
        return (1, {root: 'synced'}) if self.shared else (2, {})

    @dbus.service.method(interface, out_signature='ta{ss}')
    def GetRootProviders(self):
        return (1, {root: 'dropbox'}) if self.shared else (2, {})

    @dbus.service.signal(interface, signature='ta{ss}')
    def RootProvidersChanged(self, revision, providers):
        pass

    @dbus.service.method(interface, in_signature='as', out_signature='a(sssd)')
    def GetFileStates(self, paths):
        assert self.shared and 0 < len(paths) <= 256
        self.observed.update(paths)
        return [(p, 'synced', 'not-applicable' if p in (root + '/a0', root + '/a519') else 'remote-only', -1.) for p in paths]

    @dbus.service.signal(interface, signature='ta(sssd)')
    def FileStatesChanged(self, revision, changes):
        pass

    @dbus.service.signal(interface, signature='tas')
    def SyncRootsChanged(self, revision, paths):
        pass

    @dbus.service.method(interface, in_signature='ss')
    def OpenRoot(self, path, command):
        assert path == root
        if command == 'open':
            self.RootProvidersChanged(2, {})
            self.FileStatesChanged(1, [(root + "/paper.dspaper", "syncing", "remote-only", -1.),
                                       (root + "/a1", "syncing", "remote-only", 0.42),
                                       (root + "/a", "conflict", "remote-only", -1.),
                                       (root + "/a0", "syncing", "not-applicable", -1.)])
        elif command == 'problems':
            self.shared = False
            self.SyncRootsChanged(2, [])


bus = dbus.SessionBus()
name = dbus.service.BusName('com.rtosta.DriveSync.Desktop', bus, do_not_queue=True)
service = Files(name, '/com/rtosta/DriveSync/Files')
loop = GLib.MainLoop()
child = subprocess.Popen(sys.argv[1:] + [root])
def wait_for_child():
    if child.poll() is None:
        return True
    loop.quit()
    return False


GLib.timeout_add(50, wait_for_child)
loop.run()
sys.exit(int(child.returncode != 0 or service.shared or len(service.observed) != 523))
