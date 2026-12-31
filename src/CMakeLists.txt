set(app_root "${CMAKE_CURRENT_SOURCE_DIR}/..")
qt_add_executable(MusicPlayerApp MANUAL_FINALIZATION
    "${app_root}/App/main.cpp" Player.cpp Player.h Plugins.cpp Plugins.h)
set_target_properties(MusicPlayerApp PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
target_compile_definitions(MusicPlayerApp PRIVATE MUSICPLAYER_RELEASE="${MUSICPLAYER_RELEASE}")
if(APPLE)
    set_target_properties(MusicPlayerApp PROPERTIES MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER xyz.younglion.musicplayer
        MACOSX_BUNDLE_BUNDLE_NAME "YoungLion Music Player"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${MUSICPLAYER_RELEASE}")
endif()
if(ANDROID)
    target_sources(MusicPlayerApp PRIVATE AndroidMediaSession.cpp AndroidAudioOpen.cpp)
    string(REPLACE "." ";" android_version_parts "${MUSICPLAYER_RELEASE}")
    list(GET android_version_parts 0 android_major)
    list(GET android_version_parts 1 android_minor)
    list(GET android_version_parts 2 android_patch)
    math(EXPR android_version_code "${android_major} * 1000000 + ${android_minor} * 1000 + ${android_patch}")
    set_target_properties(MusicPlayerApp PROPERTIES
        QT_ANDROID_APP_NAME "YoungLion Music Player"
        QT_ANDROID_PACKAGE_NAME xyz.younglion.musicplayer
        QT_ANDROID_PACKAGE_SOURCE_DIR "${app_root}/integrations/android"
        QT_ANDROID_VERSION_CODE "${android_version_code}"
        QT_ANDROID_VERSION_NAME "${MUSICPLAYER_RELEASE}")
endif()
target_include_directories(MusicPlayerApp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${app_root}/sdk")
target_link_libraries(MusicPlayerApp PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Sql Qt6::Svg DefaultAppearance)

set(branding "${app_root}/MusicPlayer/Constants.qml")
set_source_files_properties("${branding}" PROPERTIES QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS Constants.qml)
set(qml_files "${branding}")
foreach(component App PlayerShell Visualizer IntegratedEffect AnalysisEffect NebulaSphere)
    set(file "${app_root}/MusicPlayerContent/${component}.qml")
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${component}.qml")
    list(APPEND qml_files "${file}")
endforeach()
# Qt's generated cache paths for source files above this directory are incompatible with MSBuild.
if(MSVC)
    set(qml_cache_option NO_CACHEGEN)
endif()
set(logo "${app_root}/MusicPlayerContent/images/musicplayer.svg")
set_source_files_properties("${logo}" PROPERTIES QT_RESOURCE_ALIAS images/musicplayer.svg)
qt_add_qml_module(MusicPlayerApp URI MusicPlayer RESOURCE_PREFIX /qt/qml
    ${qml_cache_option} QML_FILES ${qml_files} RESOURCES "${logo}")

set(younglion_assets "${app_root}/MusicPlayerContent/images/younglion")
set(younglion_files
    arrow-down.png
    arrow-up.png
    discover.png
    eye-off.png
    eye.png
    file-audio.png
    file-export.png
    file-import.png
    file-text.png
    folder-add.png
    folder-open.png
    info.png
    link-broken.png
    link-share.png
    link.png
    maximize.png
    minimize.png
    more-horizontal.png
    music-ink.png
    music.png
    pause-ink.png
    pause.png
    pen.png
    play-ink.png
    play.png
    playlist-add.png
    playlist-edit.png
    playlist-ink.png
    playlist-play.png
    playlist.png
    plus-ink.png
    plus.png
    refresh.png
    repeat.png
    save.png
    search.png
    settings.png
    shuffle.png
    skip-back.png
    skip-forward.png
    stream.png
    tag.png
    trash.png
    volume.png
    x-circle.png
    LICENSE
)
list(TRANSFORM younglion_files PREPEND "${younglion_assets}/")
qt_add_resources(MusicPlayerApp younglion_assets
    PREFIX /qt/qml/MusicPlayer/images/younglion
    BASE "${younglion_assets}"
    FILES ${younglion_files})

qt_add_resources(MusicPlayerApp app_locale
    PREFIX /i18n
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/i18n"
    FILES i18n/az.json i18n/tr.json i18n/ru.json i18n/de.json)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(MusicPlayerApp PRIVATE Mpris.cpp Mpris.h)
    target_link_libraries(MusicPlayerApp PRIVATE Qt6::DBus)
    target_compile_definitions(MusicPlayerApp PRIVATE MUSICPLAYER_MPRIS)
endif()

if(NOT IOS)
    target_sources(MusicPlayerApp PRIVATE
        LinkController.cpp LinkController.h LinkDiscovery.cpp LinkSession.cpp LinkSession.h
        LinkIdentity.cpp LinkMedia.cpp LinkExport.cpp LinkExchange.cpp LinkExchange.h)
    target_compile_definitions(MusicPlayerApp PRIVATE MUSICPLAYER_LINK)
    qt_add_resources(MusicPlayerApp link_locale PREFIX /link FILES LinkTranslations.tsv)
    if(WIN32)
        target_link_libraries(MusicPlayerApp PRIVATE crypt32 ws2_32)
        if(COMMAND stage_link_tls)
            stage_link_tls(MusicPlayerApp)
        endif()
    endif()
    target_link_libraries(MusicPlayerApp PRIVATE Qt6::Network OpenSSL::Crypto)
    if(APPLE)
        # Qt dlopens libssl. Retain it as a dependency for macdeployqt to
        # relocate with libcrypto into Contents/Frameworks.
        target_link_options(MusicPlayerApp PRIVATE
            "LINKER:-needed_library,$<TARGET_FILE:OpenSSL::SSL>")
    endif()
    if(ANDROID)
        set_property(TARGET MusicPlayerApp APPEND PROPERTY QT_ANDROID_EXTRA_LIBS
            "${link_tls}/libssl_3.so" "${link_tls}/libcrypto_3.so")
    endif()
endif()
if(NOT ANDROID AND NOT IOS)
    target_sources(MusicPlayerApp PRIVATE Catalog.cpp Catalog.h)
    target_link_libraries(MusicPlayerApp PRIVATE LibArchive::LibArchive)
    target_compile_definitions(MusicPlayerApp PRIVATE MUSICPLAYER_CATALOG)
endif()

qt_finalize_executable(MusicPlayerApp)
