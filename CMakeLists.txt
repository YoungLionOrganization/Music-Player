cmake_minimum_required(VERSION 3.21)
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()
project(MusicPlayerApp LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Multimedia Sql Svg Network)
qt_standard_project_setup(REQUIRES 6.8)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS DBus)
endif()
if(NOT ANDROID AND NOT IOS)
    if(APPLE)
        find_package(OpenSSL 3 REQUIRED COMPONENTS SSL Crypto)
    else()
        find_package(OpenSSL REQUIRED)
    endif()
    find_package(LibArchive REQUIRED)
    # Qt loads libssl dynamically, so vcpkg's import-table scan only
    # deploys libcrypto. Keep the matching DLL beside each Windows binary.
    if(WIN32 AND VCPKG_TARGET_TRIPLET MATCHES "^(arm64|x64)-windows-release$")
        find_file(LINK_SSL_DLL NAMES "libssl-3-${CMAKE_MATCH_1}.dll"
            PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin"
            NO_DEFAULT_PATH REQUIRED)
        function(stage_link_tls target)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${LINK_SSL_DLL}" "$<TARGET_FILE_DIR:${target}>"
                VERBATIM)
        endfunction()
    endif()
elseif(ANDROID)
    include(cmake/AndroidTLS.cmake)
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/releases/release.json" release_metadata)
string(JSON MUSICPLAYER_RELEASE GET "${release_metadata}" version)
qt_add_plugin(DefaultAppearance STATIC CLASS_NAME DefaultAppearance plugins/DefaultAppearance.cpp)
target_include_directories(DefaultAppearance PRIVATE sdk)
target_link_libraries(DefaultAppearance PRIVATE Qt6::Core)
add_subdirectory(src)

if(NOT ANDROID AND NOT IOS)
    qt_add_plugin(SpectrumExample SHARED CLASS_NAME SpectrumExample plugins/spectrum/Spectrum.cpp)
    target_include_directories(SpectrumExample PRIVATE sdk)
    target_link_libraries(SpectrumExample PRIVATE Qt6::Core)
    qt_add_resources(SpectrumExample radial PREFIX /younglion/radial
        BASE plugins/spectrum FILES plugins/spectrum/Radial.qml)
    set_target_properties(SpectrumExample PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples/spectrum"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples/spectrum")
endif()

include(CTest)
if(BUILD_TESTING AND NOT ANDROID AND NOT IOS)
    add_executable(LinkDiscoveryTest tests/link-discovery.cpp src/LinkDiscovery.cpp)
    target_include_directories(LinkDiscoveryTest PRIVATE src)
    target_link_libraries(LinkDiscoveryTest PRIVATE Qt6::Network)
    if(WIN32)
        target_link_libraries(LinkDiscoveryTest PRIVATE ws2_32)
    endif()
    add_test(NAME local-link-discovery COMMAND LinkDiscoveryTest)
    add_executable(LinkMediaTest tests/link-media.cpp src/LinkMedia.cpp)
    target_include_directories(LinkMediaTest PRIVATE src)
    target_link_libraries(LinkMediaTest PRIVATE Qt6::Core)
    add_test(NAME local-link-media COMMAND LinkMediaTest)
    add_executable(LinkSessionTest tests/link-session.cpp src/LinkDiscovery.cpp src/LinkExchange.h src/LinkExchange.cpp src/LinkMedia.cpp src/LinkExport.cpp src/LinkSession.h src/LinkSession.cpp src/LinkIdentity.cpp)
    target_include_directories(LinkSessionTest PRIVATE src)
    target_link_libraries(LinkSessionTest PRIVATE Qt6::Multimedia Qt6::Sql Qt6::Network OpenSSL::Crypto)
    if(WIN32)
        target_link_libraries(LinkSessionTest PRIVATE crypt32 ws2_32)
    endif()
    if(COMMAND stage_link_tls)
        stage_link_tls(LinkSessionTest)
        target_compile_definitions(LinkSessionTest PRIVATE LINK_CHECK_WINDOWS_TLS)
    endif()
    add_test(NAME local-link-session COMMAND LinkSessionTest)
    foreach(scenario refuse-pair wrong-pin revoked)
        add_test(NAME local-link-${scenario} COMMAND LinkSessionTest --trust ${scenario})
    endforeach()
    add_test(NAME local-link-sync COMMAND LinkSessionTest --link)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_test(NAME local-link-lan COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/link-lan.sh $<TARGET_FILE:LinkSessionTest>)
        set_tests_properties(local-link-lan PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    add_test(NAME local-link-quota COMMAND LinkSessionTest --link --quota)
    add_test(NAME local-link-duplex COMMAND LinkSessionTest --link --duplex)
    add_test(NAME local-link-playback COMMAND LinkSessionTest --link --playback)
    add_test(NAME local-link-interrupt COMMAND LinkSessionTest --link --interrupt)
    add_test(NAME local-link-refuse COMMAND LinkSessionTest --refuse)
    add_test(NAME local-link-unauthorized COMMAND LinkSessionTest --unauthorized)
    add_test(NAME local-link-edits COMMAND LinkSessionTest --link --edits)
    add_test(NAME local-link-reconnect COMMAND LinkSessionTest --link --reconnect)
    add_test(NAME local-link-studio COMMAND LinkSessionTest --link --studio)
    add_test(NAME local-link-publisher COMMAND LinkSessionTest --publisher ${CMAKE_CURRENT_SOURCE_DIR}/tests/local-link-studio-v1.json)
    add_test(NAME local-link-copy-retry COMMAND LinkSessionTest --publisher ${CMAKE_CURRENT_SOURCE_DIR}/tests/local-link-studio-v1.json --copy-retry)
    add_test(NAME local-link-demand COMMAND LinkSessionTest --link --demand)
    add_test(NAME local-link-tags COMMAND LinkSessionTest --link --tags)
    add_test(NAME local-link-assets COMMAND LinkSessionTest --assets)
    add_test(NAME local-link-withheld COMMAND LinkSessionTest --assets --deny)
    add_test(NAME local-link-metadata COMMAND LinkSessionTest --assets --metadata)
    add_executable(LocalLinkIdentityTest tests/local-link-identity.cpp src/LinkIdentity.cpp)
    target_include_directories(LocalLinkIdentityTest PRIVATE src)
    target_link_libraries(LocalLinkIdentityTest PRIVATE Qt6::Network OpenSSL::Crypto)
    if(WIN32)
        target_link_libraries(LocalLinkIdentityTest PRIVATE crypt32)
    endif()
    if(COMMAND stage_link_tls)
        stage_link_tls(LocalLinkIdentityTest)
    endif()
    add_test(NAME local-link-identity COMMAND LocalLinkIdentityTest)
    get_property(link_tests DIRECTORY PROPERTY TESTS)
    list(FILTER link_tests INCLUDE REGEX "^local-link-")
    set_tests_properties(${link_tests} PROPERTIES TIMEOUT 60)
    if(APPLE)
        # Qt scans DYLD_LIBRARY_PATH for versioned dylibs in non-bundle tests.
        # The default search misses Homebrew's /opt/homebrew prefix on arm64.
        get_filename_component(link_tls_dir "${OPENSSL_SSL_LIBRARY}" DIRECTORY)
        set_property(TEST ${link_tests} APPEND PROPERTY ENVIRONMENT
            "DYLD_LIBRARY_PATH=${link_tls_dir}:$ENV{DYLD_LIBRARY_PATH}")
    endif()
    add_executable(LocalLinkFrameTest tests/local-link-frame.cpp)
    target_include_directories(LocalLinkFrameTest PRIVATE src)
    target_link_libraries(LocalLinkFrameTest PRIVATE Qt6::Core)
    add_test(NAME local-link-frame COMMAND LocalLinkFrameTest ${CMAKE_CURRENT_SOURCE_DIR}/tests/local-link-v1.json)
    qt_add_executable(PlayerQueueTest tests/player-queue.cpp src/Player.cpp src/Player.h)
    target_include_directories(PlayerQueueTest PRIVATE src)
    target_link_libraries(PlayerQueueTest PRIVATE Qt6::Gui Qt6::Multimedia Qt6::Sql Qt6::Network)
    add_executable(Mp3DurationTest tests/mp3-duration.cpp)
    target_include_directories(Mp3DurationTest PRIVATE src)
    target_link_libraries(Mp3DurationTest PRIVATE Qt6::Core)
    add_test(NAME mp3-duration COMMAND Mp3DurationTest)
    add_executable(WaveformScopeTest tests/waveform-scope.cpp)
    target_include_directories(WaveformScopeTest PRIVATE src)
    add_test(NAME waveform-scope COMMAND WaveformScopeTest)
    add_executable(TrackTransitionTest tests/track-transition.cpp)
    target_include_directories(TrackTransitionTest PRIVATE src)
    add_test(NAME track-transition COMMAND TrackTransitionTest)
    add_executable(LiveAnalysisTest tests/live-analysis.cpp)
    target_include_directories(LiveAnalysisTest PRIVATE src)
    add_test(NAME live-analysis COMMAND LiveAnalysisTest)
    add_test(NAME player-queue COMMAND PlayerQueueTest)
    add_test(NAME queue-failures COMMAND PlayerQueueTest --queue-failures)
    set_tests_properties(queue-failures PROPERTIES TIMEOUT 35
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;QT_MEDIA_BACKEND=ffmpeg")
    add_test(NAME player-transport COMMAND PlayerQueueTest --transport)
    foreach(case IN ITEMS previous stop next filtered invalid-index past-end)
        add_test(NAME restore-${case} COMMAND PlayerQueueTest --restore-case ${case})
        set_tests_properties(restore-${case} PROPERTIES TIMEOUT 15
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;QT_MEDIA_BACKEND=ffmpeg")
    endforeach()
    add_test(NAME player-deadline COMMAND PlayerQueueTest --deadline)
    add_test(NAME stream-recovery COMMAND PlayerQueueTest --stream-recovery)
    add_test(NAME playback-speed COMMAND PlayerQueueTest --speed)
    add_test(NAME player-navigation COMMAND PlayerQueueTest --navigation)
    add_test(NAME queue-clear COMMAND PlayerQueueTest --queue-clear)
    add_test(NAME queue-scale COMMAND PlayerQueueTest --queue-scale)
    add_test(NAME queue-groups COMMAND PlayerQueueTest --queue-groups)
    add_test(NAME queue-identity COMMAND PlayerQueueTest --queue-identity)
    add_test(NAME shuffle-history COMMAND PlayerQueueTest --shuffle-history)
    set_tests_properties(player-deadline stream-recovery playback-speed player-navigation queue-clear queue-scale queue-groups queue-identity shuffle-history PROPERTIES TIMEOUT 40
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;QT_MEDIA_BACKEND=ffmpeg;no_proxy=127.0.0.1")
    add_test(NAME player-shuffle COMMAND PlayerQueueTest --shuffle)
    add_test(NAME player-locked COMMAND PlayerQueueTest --locked)
    add_test(NAME player-watch COMMAND PlayerQueueTest --watch)
    add_test(NAME player-folder-link COMMAND PlayerQueueTest --folder-link)
    set_tests_properties(player-folder-link PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1"
        TIMEOUT 60)
    add_test(NAME player-lazy-library COMMAND PlayerQueueTest --measure-library 10000)
    add_test(NAME player-details COMMAND PlayerQueueTest --details)
    target_sources(MusicPlayerApp PRIVATE tests/shell-session.cpp)
    target_compile_definitions(MusicPlayerApp PRIVATE MUSICPLAYER_SHELL_TEST)
    add_test(NAME shell-session COMMAND $<TARGET_FILE:MusicPlayerApp> --verify-shell-session
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins/compact/manifest.json)
    set_tests_properties(shell-session PROPERTIES TIMEOUT 35
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_MEDIA_BACKEND=ffmpeg")
    add_test(NAME playlist-ui COMMAND $<TARGET_FILE:MusicPlayerApp> --verify-playlist-ui)
    add_test(NAME theme-ui COMMAND $<TARGET_FILE:MusicPlayerApp> --verify-theme)
    set_tests_properties(playlist-ui theme-ui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 20)
    set_tests_properties(player-queue player-transport player-shuffle player-locked player-watch player-details player-lazy-library PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1"
        TIMEOUT 180)
endif()
if(BUILD_TESTING AND TARGET SpectrumExample)
    add_test(NAME plugin-startup COMMAND ${CMAKE_COMMAND}
        -DAPP=$<TARGET_FILE:MusicPlayerApp> -DNATIVE=$<TARGET_FILE:SpectrumExample>
        -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/startup.cmake)
    set_tests_properties(plugin-startup PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_program(DBUS_RUN_SESSION dbus-run-session)
    find_program(FFMPEG_EXECUTABLE ffmpeg)
    find_program(BUSCTL_EXECUTABLE busctl)
    find_program(PYTHON3_EXECUTABLE python3)
    if(FFMPEG_EXECUTABLE AND PYTHON3_EXECUTABLE)
        add_test(NAME session-restore COMMAND ${PYTHON3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/session-restore.py
            $<TARGET_FILE:PlayerQueueTest> ${FFMPEG_EXECUTABLE})
        set_tests_properties(session-restore PROPERTIES TIMEOUT 60
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg")
        add_test(NAME player-mp3-timeline COMMAND ${PYTHON3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/mp3-timeline.py
            $<TARGET_FILE:PlayerQueueTest> ${FFMPEG_EXECUTABLE})
        set_tests_properties(player-mp3-timeline PROPERTIES TIMEOUT 60
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg")
        foreach(format IN ITEMS wav flac mp3 ogg m4a malformed)
            add_test(NAME player-format-${format} COMMAND ${PYTHON3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/local-formats.py
                $<TARGET_FILE:PlayerQueueTest> ${FFMPEG_EXECUTABLE} ${format})
            set_tests_properties(player-format-${format} PROPERTIES TIMEOUT 25
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg;QT_LOGGING_RULES=younglion.playback.info=true")
        endforeach()
    else()
        message(STATUS "Local format qualification unavailable (requires ffmpeg and python3)")
    endif()
    if(FFMPEG_EXECUTABLE)
        add_executable(LinkExportTest tests/link-export.cpp src/LinkExport.cpp src/LinkMedia.cpp)
        target_include_directories(LinkExportTest PRIVATE src)
        target_link_libraries(LinkExportTest PRIVATE Qt6::Multimedia)
        add_test(NAME local-link-export COMMAND LinkExportTest ${FFMPEG_EXECUTABLE})
        add_test(NAME tagged-details COMMAND PlayerQueueTest --tagged ${FFMPEG_EXECUTABLE})
        set_tests_properties(tagged-details PROPERTIES TIMEOUT 20
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg")
        add_test(NAME player-mp3-artwork COMMAND PlayerQueueTest --mp3-artwork ${FFMPEG_EXECUTABLE})
        set_tests_properties(player-mp3-artwork PROPERTIES TIMEOUT 60
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg")
    endif()
    if(DBUS_RUN_SESSION AND FFMPEG_EXECUTABLE AND BUSCTL_EXECUTABLE)
        add_test(NAME linux-media-controls COMMAND ${DBUS_RUN_SESSION} --
            bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mpris.sh
            $<TARGET_FILE:MusicPlayerApp> ${FFMPEG_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/plugins/compact/manifest.json)
        set_tests_properties(linux-media-controls PROPERTIES TIMEOUT 20)
        if(PYTHON3_EXECUTABLE)
            add_test(NAME live-previous COMMAND ${DBUS_RUN_SESSION} --
                ${PYTHON3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/live-previous.py
                $<TARGET_FILE:MusicPlayerApp> ${FFMPEG_EXECUTABLE})
            set_tests_properties(live-previous PROPERTIES TIMEOUT 40
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_MEDIA_BACKEND=ffmpeg")
        endif()
    endif()
endif()

if(NOT ANDROID)
    include(GNUInstallDirs)
    install(FILES MusicPlayerContent/images/younglion/LICENSE
        DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME YoungLionAssets-LICENSE.txt)
    install(TARGETS MusicPlayerApp BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        install(FILES integrations/linux/xyz.younglion.musicplayer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
        install(FILES MusicPlayerContent/images/musicplayer.svg
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
            RENAME xyz.younglion.musicplayer.svg)
        option(MUSICPLAYER_NATIVE_PACKAGES "Configure Debian and RPM packages" OFF)
        if(MUSICPLAYER_NATIVE_PACKAGES)
            include(cmake/NativeLinuxPackages.cmake)
        endif()
    else()
        qt_generate_deploy_qml_app_script(TARGET MusicPlayerApp OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
        install(SCRIPT ${deploy_script})
    endif()
endif()
