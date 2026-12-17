# Nextray

Fast, native [NextDNS](https://nextdns.io) switch for the KDE Plasma system tray.

## Features

- **On / Off** from the tray; off stays off after a reboot.
- **Profile** switching by NextDNS profile ID.
- **Test** that DNS queries really go through NextDNS, with the protocol, server and response time.
- **Notifications** when NextDNS is turned on or off, its profile changes or the service fails.
- **No polling**: the app sleeps until systemd reports a change.

## Install

On Arch Linux and Fedora, Nextray comes from a package repository and updates with the rest of the system.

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

The Fedora package is built for the current Fedora release only. On Arch, the `nextdns` package it needs comes from
the [AUR](https://aur.archlinux.org/packages/nextdns); CachyOS has it in its repositories.

## Usage

Nextray lives in the system tray. Enter your profile ID, found on [my.nextdns.io](https://my.nextdns.io) in the Setup
tab, and turn NextDNS on.

| In the tray  | Action                           |
| ------------ | -------------------------------- |
| Click        | Open the window                  |
| Middle-click | Turn NextDNS on or off           |
| Right-click  | Menu: on/off, test, window, quit |

A keyboard shortcut for turning NextDNS on or off can be set in System Settings > Keyboard > Shortcuts.

## Build from source

Requires Qt 6.5+, CMake, Ninja and a C++23 compiler.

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
