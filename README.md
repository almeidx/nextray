# Nextray

Fast, native [NextDNS](https://nextdns.io) switch for the KDE Plasma system tray. It drives the
[nextdns CLI](https://github.com/nextdns/nextdns) and its systemd service.

## Features

- **On / Off** from the tray: middle-click the icon, or use its menu. Off stays off after a reboot.
- **Profile**: type your NextDNS profile ID in the window and apply it.
- **Test**: checks with [test.nextdns.io](https://test.nextdns.io) that DNS queries really go through NextDNS, and shows
  the protocol, the NextDNS server that answered and how long it took.
- **Notifications** when NextDNS is turned on or off, its profile changes, or the service fails.

- **No polling**: the service's state arrives as systemd D-Bus signals, so the app stays asleep while idle.

## Install

On Arch Linux and Fedora, Nextray comes from a package repository and updates with the rest of the system. It
needs the `nextdns` package: CachyOS has it in its repositories, on Arch Linux it is in the
[AUR](https://aur.archlinux.org/packages/nextdns), and on Fedora it comes from the NextDNS repository.

```sh
# Arch
curl -fsSL https://pkgs.almeidx.dev/key.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key E24E5216F8F7623055A806469D332CA71800DFB8
printf '\n[almeidx]\nServer = https://pkgs.almeidx.dev/arch/$arch\n' | sudo tee -a /etc/pacman.conf
sudo pacman -Sy nextray
```

```sh
# Fedora
sudo curl -Ls https://repo.nextdns.io/nextdns.repo -o /etc/yum.repos.d/nextdns.repo
sudo tee /etc/yum.repos.d/almeidx.repo << 'EOF'
[almeidx]
name=almeidx
baseurl=https://pkgs.almeidx.dev/fedora/$releasever/$basearch
gpgcheck=1
repo_gpgcheck=1
gpgkey=https://pkgs.almeidx.dev/key.asc
skip_if_unavailable=1
EOF
sudo dnf install nextray
```

The Fedora package is built for the current Fedora release only.

## Usage

Start Nextray from the application menu. It opens its window and stays in the system tray, and starts with your
session (in the tray only). Enter your profile ID, found on [my.nextdns.io](https://my.nextdns.io) in the Setup tab, and
turn NextDNS on.

| In the tray  | Action                                       |
| ------------ | -------------------------------------------- |
| Click        | Open the window                              |
| Middle-click | Turn NextDNS on or off                       |
| Right-click  | Menu: on/off, test, window, quit             |

`nextray --toggle` turns NextDNS on or off, and `--background` starts in the tray without the window. To toggle
with a keyboard shortcut, give one to **Turn NextDNS On or Off** under Nextray in System Settings > Keyboard >
Shortcuts.

Settings are kept in `~/.config/nextray/nextray.conf`; the profile lives in `/etc/nextdns.conf`.

### What it changes

Nextray changes nothing itself: `nextray-helper` does, run as root through pkexec, and it only accepts these
three commands:

| Command | Runs |
| --- | --- |
| On | `nextdns config set -auto-activate=true` if needed, then `systemctl enable --now nextdns.service`; `nextdns install` instead when the service is not installed yet |
| Off | `systemctl disable --now nextdns.service` |
| Profile | `nextdns config set -profile=<id>`, then `systemctl try-restart nextdns.service` |

With `auto-activate`, nextdns points the system resolver at itself while it runs and restores the previous one when it
stops. Setting the profile replaces the profile without a condition in `/etc/nextdns.conf`; conditional profiles
(`<condition>=<id>`) are left as they are.

The package's polkit action, `io.github.almeidx.nextray.manage`, lets the active local session run the helper
without a password, as NetworkManager does for network control. To ask for an administrator password instead, add a
polkit rule, such as `/etc/polkit-1/rules.d/50-nextray.rules`:

```js
polkit.addRule(function (action, subject) {
  if (action.id == "io.github.almeidx.nextray.manage") return polkit.Result.AUTH_ADMIN_KEEP;
});
```

## Build from source

Requires Qt 6.5+, CMake, Ninja and a C++23 compiler; at runtime, nextdns, polkit and systemd.

```sh
# Arch
cd packaging && makepkg -sif

# Fedora
sudo dnf install rpm-build
sudo dnf builddep packaging/nextray.spec
rpmbuild -bb --build-in-place --define "_topdir $PWD/rpmbuild" packaging/nextray.spec
sudo dnf install ./rpmbuild/RPMS/*/nextray-[0-9]*.rpm
```

## License

[Apache License 2.0](LICENSE)
