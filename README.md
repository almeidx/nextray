# Nextray

Fast, native [NextDNS](https://nextdns.io) switch for the KDE Plasma system tray.

## Features

- **On / Off** from the tray; off stays off after a reboot.
- **Profile** switching by NextDNS profile ID.
- **Test** that DNS queries really go through NextDNS, with the protocol, server and response time.
- **Notifications** when NextDNS is turned on or off, its profile changes or the service fails.
- **No polling**: the app sleeps until systemd reports a change.

## Install

On Arch Linux, RHEL 10, Debian 13 and Ubuntu 26.04, Nextray comes from a package repository and updates with the rest
of the system.

### 1. Add the repository

You only need to do this once. [My other apps](https://almeidx.dev/projects) come from the same repository.

```sh
# Arch
curl -fsSL https://pkgs.almeidx.dev/key.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key E24E5216F8F7623055A806469D332CA71800DFB8
grep -q '^\[almeidx\]' /etc/pacman.conf ||
  printf '\n[almeidx]\nServer = https://pkgs.almeidx.dev/arch/$arch\n' | sudo tee -a /etc/pacman.conf
```

```sh
# RHEL 10, AlmaLinux 10, Rocky Linux 10
sudo tee /etc/yum.repos.d/almeidx.repo << 'EOF'
[almeidx]
name=almeidx
baseurl=https://pkgs.almeidx.dev/rpm/$basearch
gpgcheck=1
repo_gpgcheck=1
gpgkey=https://pkgs.almeidx.dev/key.asc
EOF
```

```sh
# Debian 13, Ubuntu 26.04
sudo install -d /etc/apt/keyrings
sudo curl -fsSL https://pkgs.almeidx.dev/key.asc -o /etc/apt/keyrings/almeidx.asc
echo "deb [signed-by=/etc/apt/keyrings/almeidx.asc] https://pkgs.almeidx.dev/apt stable main" |
  sudo tee /etc/apt/sources.list.d/almeidx.list
```

### 2. Install Nextray

RHEL and Debian also need the NextDNS repository, for the `nextdns` package.

```sh
# Arch
sudo pacman -Syu nextray
```

```sh
# RHEL 10, AlmaLinux 10, Rocky Linux 10
sudo curl -Ls https://repo.nextdns.io/nextdns.repo -o /etc/yum.repos.d/nextdns.repo
sudo dnf install nextray
```

```sh
# Debian 13, Ubuntu 26.04
sudo curl -fsSL https://repo.nextdns.io/nextdns.gpg -o /etc/apt/keyrings/nextdns.gpg
echo "deb [signed-by=/etc/apt/keyrings/nextdns.gpg] https://repo.nextdns.io/deb stable main" |
  sudo tee /etc/apt/sources.list.d/nextdns.list
sudo apt update && sudo apt install nextray
```

Arch is the main target. The RPM is built on AlmaLinux 10 and the Debian package on Debian 13; they install on newer
releases and get less testing. On Arch, the `nextdns` package Nextray needs comes from the
[AUR](https://aur.archlinux.org/packages/nextdns); CachyOS has it in its repositories.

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

# RHEL 10, with the CRB repository enabled
sudo dnf install rpm-build 'dnf-command(builddep)'
sudo dnf builddep packaging/nextray.spec
rpmbuild -bb --build-in-place --define "_topdir $PWD/rpmbuild" packaging/nextray.spec
sudo dnf install ./rpmbuild/RPMS/*/nextray-[0-9]*.rpm

# Debian 13, Ubuntu 26.04
sudo apt install cmake ninja-build g++ file dpkg-dev qt6-base-dev
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
(cd build && cpack -G DEB)
sudo apt install ./build/nextray_*.deb
```

## License

[Apache License 2.0](LICENSE)
