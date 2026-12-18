Name:           nextray
# Version, Release and the changelog are updated by .github/scripts/bump-version.sh when a release is prepared.
Version:        1.0.0
Release:        1%{?dist}
Summary:        NextDNS on/off and profile switching from the KDE Plasma system tray
License:        Apache-2.0
URL:            https://github.com/almeidx/nextray
Source:         %{url}/archive/v%{version_no_tilde}/%{name}-%{version_no_tilde}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6Network)
BuildRequires:  desktop-file-utils
# From the NextDNS repository: https://repo.nextdns.io/nextdns.repo
Requires:       nextdns
# pkexec runs nextray-helper as root.
Requires:       polkit
Requires:       systemd
# Owns the hicolor directories the icons install into.
Requires:       hicolor-icon-theme

%description
Nextray turns NextDNS on and off and switches its profile from the system
tray, through the nextdns CLI and its systemd service. It can also check that
DNS queries really go through NextDNS.

%prep
%autosetup -n %{name}-%{version_no_tilde}

%build
%cmake
%cmake_build

%install
%cmake_install

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/%{name}.desktop

%files
%license LICENSE
%doc README.md
%{_bindir}/%{name}
%dir %{_libexecdir}/%{name}
%{_libexecdir}/%{name}/%{name}-helper
%{_datadir}/polkit-1/actions/io.github.almeidx.nextray.policy
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{_datadir}/icons/hicolor/*/apps/%{name}.svg

%changelog
* Fri Dec 18 2026 almeidx - 1.0.0-1
- Update to 1.0.0

* Fri Dec 18 2026 almeidx - 0.1.1~alpha.1-1
- Update to 0.1.1-alpha.1

* Fri Oct 23 2026 almeidx - 0.1.0-1
- Initial package
