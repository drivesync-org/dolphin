# DriveSync for Dolphin

See the status of your synchronized files without leaving the KDE Plasma file manager.

This optional extension connects Dolphin to [DriveSync](https://drivesync-org.github.io/).

<img src="docs/images/folders.png" alt="Three DriveSync folders in Dolphin: two with the Google Drive logo and one with the Dropbox logo, each with an icon that shows its status" width="700">

## What it does

- Shows the logo of Google Drive or Dropbox on your synchronized folders.
- Shows on each file what is synchronized, in progress, only online or in need of attention.
- Opens the account in DriveSync, or its problems, from the menu of a file or folder.

DriveSync keeps synchronizing your files with or without the extension.

## Requirements

- Dolphin for KDE Plasma 6
- DriveSync 0.1.4 or later, installed as a Flatpak

The logos on the folders need Dolphin 26.12.0. With other versions, the status icons and the
menu still work.

## Install

### Fedora 44 and 45

```sh
sudo dnf copr enable rafatosta/drivesync
sudo dnf install drivesync-dolphin
```

Then [turn on the details](#turn-on-the-details). You can also download the package from the
[releases page](https://github.com/drivesync-org/dolphin/releases/latest).

### Other distributions

There are no packages for other distributions yet, but you can
[build it from source](docs/BUILD.md#build-from-source).

## Turn on the details

1. Open DriveSync and turn on **Share Synchronization Details** under
   **Preferences → Desktop Integration**. This also lets other apps in your session see
   file names and local folder paths.
2. Close all Dolphin windows and open it again.

If you prefer plain folders, turn off **Show Service Logos on Folders** in the same place.

## What the icons mean

<img src="docs/images/files.png" alt="A synchronized folder in Dolphin with five items: two synchronized, one with a problem, one synchronizing and one only online" width="700">

- **Green check:** synchronized.
- **Blue arrows:** synchronizing.
- **Blue download arrow:** downloading.
- **Cloud:** only online. It takes up no space until you open it.
- **Red cross:** needs your attention. Open the menu of the file to see the problem.
- **Warning sign:** waiting to be synchronized.
- **Information sign:** being checked.

## Files on demand

Open a file that is only online and follow the download on its icon:

<img src="docs/images/on-demand.gif" alt="A video with a cloud icon is opened in Dolphin, shows a download arrow and then becomes a normal file with a green check" width="700">

## DriveSync in the menu

Right-click one synchronized file or folder:

- **Open in DriveSync** opens its account.
- **Show problems in DriveSync** opens the problems of that account.

<img src="docs/images/menu.png" alt="The menu of a synchronized folder in Dolphin, with the options Open in DriveSync and Show problems in DriveSync" width="350">

## Update

On Fedora, run `sudo dnf upgrade`. Then close all Dolphin windows and open it again.

## Remove

On Fedora, run `sudo dnf remove drivesync-dolphin`. DriveSync and your files are not affected.

## Something not working?

- **No icons and no menu options:** check that DriveSync is running and that
  **Share Synchronization Details** is on, then close Dolphin and open it again.
- **No logos on the folders:** check that `dolphin --version` shows 26.12.0 and that
  **Show Service Logos on Folders** is on. Folders with an icon you chose keep that icon.

If the problem continues, [open an issue](https://github.com/drivesync-org/dolphin/issues).

## License

[GPL-3.0 or later](LICENSE)
