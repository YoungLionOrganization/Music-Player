Name:           younglion-music-player
Version:        VERSION_PLACEHOLDER
Release:        1%{?dist}
Summary:        YoungLion Music Player
License:        GPL-3.0-only
URL:            https://github.com/YoungLionOrganization/Music-Player
Source0:        %{name}-%{version}.tar.gz
BuildRequires:  gcc-c++, cmake, ninja-build
BuildRequires:  qt6-qtbase-devel >= 6.8, qt6-qtdeclarative-devel >= 6.8
BuildRequires:  qt6-qtmultimedia-devel >= 6.8, qt6-qtsvg-devel
BuildRequires:  openssl-devel, libarchive-devel
Requires:       qt6-qtdeclarative, qt6-qtmultimedia, qt6-qtbase
%description
Qt Quick music player with audio visualizers and extensions.
%prep
%autosetup
%build
%cmake -DBUILD_TESTING=OFF
%cmake_build
%install
%cmake_install
%files
%license LICENSE
%doc README.md
%{_bindir}/MusicPlayerApp
%{_datadir}/applications/xyz.younglion.musicplayer.desktop
%{_datadir}/icons/hicolor/scalable/apps/xyz.younglion.musicplayer.svg
%{_datadir}/doc/MusicPlayerApp/YoungLionAssets-LICENSE.txt
