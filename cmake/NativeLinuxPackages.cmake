set(CPACK_PACKAGE_NAME "younglion-music-player")
set(CPACK_PACKAGE_VENDOR "Young Lion")
set(CPACK_PACKAGE_CONTACT "Young Lion <contact@younglion.xyz>")
set(CPACK_PACKAGE_VERSION "${MUSICPLAYER_RELEASE}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Desktop music player with audio visualizers and extensions")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/YoungLionOrganization/Music-Player")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")

# ELF dependencies come from the distribution libraries linked by this build. QML
# imports and runtime plugins need explicit dependencies because they load lazily.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_SECTION "sound")
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libqt6sql6-sqlite, qml6-module-qtcore, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qml6-module-qtquick, qml6-module-qtquick-window, qml6-module-qtquick-controls, qml6-module-qtquick-dialogs, qml6-module-qtquick-layouts, qml6-module-qtquick-templates")

set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-only")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Multimedia")
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase, qt6-qtdeclarative")
# Fedora also supports RPM v6. Keep the v4 package format for existing signers.
set(CPACK_RPM_SPEC_MORE_DEFINE "%define _rpmformat 4")

install(FILES LICENSE README.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")
# Keep runnable extensions available when the package manager omits documentation.
set(native_examples "${CMAKE_INSTALL_LIBEXECDIR}/younglion-music-player/examples")
install(DIRECTORY plugins/compact DESTINATION "${native_examples}")
install(TARGETS SpectrumExample LIBRARY DESTINATION "${native_examples}/spectrum")
include(CPack)
