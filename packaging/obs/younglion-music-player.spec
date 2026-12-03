Name:           younglion-music-player
Version:        VERSION_PLACEHOLDER
Release:        0
Summary:        YoungLion Music Player
License:        GPL-3.0-only
URL:            https://github.com/YoungLionOrganization/Music-Player
Source0:        %{name}-%{version}.tar.gz
BuildRequires:  gcc-c++, cmake, ninja, pkgconfig
BuildRequires:  cmake(Qt6Core) >= 6.8
BuildRequires:  cmake(Qt6Quick) >= 6.8
BuildRequires:  cmake(Qt6QuickControls2) >= 6.8
BuildRequires:  cmake(Qt6Multimedia) >= 6.8
BuildRequires:  cmake(Qt6Sql), cmake(Qt6Svg), cmake(Qt6DBus), cmake(Qt6Network)
BuildRequires:  pkgconfig(openssl), pkgconfig(libarchive)

%description
Qt Quick music player with audio visualizers and extensions.

%prep
%autosetup

%build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=%{_prefix} -DBUILD_TESTING=OFF
cmake --build build --parallel 2

%install
DESTDIR=%{buildroot} cmake --install build

%files
%license LICENSE
%doc README.md
%{_bindir}/MusicPlayerApp
%{_datadir}/applications/xyz.younglion.musicplayer.desktop
%{_datadir}/icons/hicolor/scalable/apps/xyz.younglion.musicplayer.svg
%{_datadir}/doc/MusicPlayerApp/YoungLionAssets-LICENSE.txt
