cmake_minimum_required(VERSION 3.21)
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()
project(MusicPlayerApp LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Multimedia Sql Svg)
qt_standard_project_setup(REQUIRES 6.8)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS DBus)
endif()
if(NOT ANDROID AND NOT IOS)
    find_package(Qt6 REQUIRED COMPONENTS Network)
    find_package(OpenSSL REQUIRED)
    find_package(LibArchive REQUIRED)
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
    add_executable(LocalLinkIdentityTest tests/local-link-identity.cpp src/LinkIdentity.cpp)
    target_include_directories(LocalLinkIdentityTest PRIVATE src)
    target_link_libraries(LocalLinkIdentityTest PRIVATE Qt6::Network OpenSSL::Crypto)
    if(WIN32)
        target_link_libraries(LocalLinkIdentityTest PRIVATE crypt32)
    endif()
    add_test(NAME local-link-identity COMMAND LocalLinkIdentityTest)
    add_executable(LocalLinkFrameTest tests/local-link-frame.cpp)
    target_include_directories(LocalLinkFrameTest PRIVATE src)
    target_link_libraries(LocalLinkFrameTest PRIVATE Qt6::Core)
    add_test(NAME local-link-frame COMMAND LocalLinkFrameTest ${CMAKE_CURRENT_SOURCE_DIR}/tests/local-link-v1.json)
    qt_add_executable(PlayerQueueTest tests/player-queue.cpp src/Player.cpp src/Player.h)
    target_include_directories(PlayerQueueTest PRIVATE src)
    target_link_libraries(PlayerQueueTest PRIVATE Qt6::Gui Qt6::Multimedia Qt6::Sql)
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
    add_test(NAME player-transport COMMAND PlayerQueueTest --transport)
    add_test(NAME player-shuffle COMMAND PlayerQueueTest --shuffle)
    add_test(NAME player-locked COMMAND PlayerQueueTest --locked)
    add_test(NAME player-watch COMMAND PlayerQueueTest --watch)
    add_test(NAME player-details COMMAND PlayerQueueTest --details)
    add_test(NAME playlist-ui COMMAND $<TARGET_FILE:MusicPlayerApp> --verify-playlist-ui)
    add_test(NAME theme-ui COMMAND $<TARGET_FILE:MusicPlayerApp> --verify-theme)
    set_tests_properties(playlist-ui theme-ui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 20)
    set_tests_properties(player-queue player-transport player-shuffle player-locked player-watch player-details PROPERTIES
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
    if(FFMPEG_EXECUTABLE)
        add_test(NAME tagged-details COMMAND PlayerQueueTest --tagged ${FFMPEG_EXECUTABLE})
        set_tests_properties(tagged-details PROPERTIES TIMEOUT 20
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MEDIA_BACKEND=ffmpeg")
    endif()
    if(DBUS_RUN_SESSION AND FFMPEG_EXECUTABLE AND BUSCTL_EXECUTABLE)
        add_test(NAME linux-media-controls COMMAND ${DBUS_RUN_SESSION} --
            bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mpris.sh
            $<TARGET_FILE:MusicPlayerApp> ${FFMPEG_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/plugins/compact/manifest.json)
        set_tests_properties(linux-media-controls PROPERTIES TIMEOUT 20)
        find_program(PYTHON3_EXECUTABLE python3)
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
