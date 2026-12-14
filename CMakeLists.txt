cmake_minimum_required(VERSION 3.21)

project(Kestrel VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    Sql
    WebEngineCore
    WebEngineQuick
)
find_package(Qt6 6.8 QUIET COMPONENTS Test)

qt_standard_project_setup(REQUIRES 6.8)

# ---------------------------------------------------------------------------
# Core library: everything except the application entry point.
#
# Keeping the shell in a static library lets the test suite exercise real
# services (database, settings, themes, tabs) without duplicating sources.
# ---------------------------------------------------------------------------

file(GLOB_RECURSE KESTREL_CORE_HEADERS CONFIGURE_DEPENDS
    app/*.h
    core/*.h
    customization/*.h
    engines/*.h
    services/*.h
)

set(KESTREL_CORE_SOURCES
    app/Application.cpp
    app/BrowserController.cpp

    core/navigation/AddressResolver.cpp
    core/permissions/PermissionManager.cpp
    core/profiles/ProfileManager.cpp
    core/sessions/SessionService.cpp
    core/storage/Database.cpp
    core/tabs/BrowserTab.cpp
    core/tabs/TabManager.cpp

    customization/animations/MotionManager.cpp
    customization/components/ComponentRegistry.cpp
    customization/layouts/LayoutManager.cpp
    customization/themes/ThemeManager.cpp

    engines/api/EngineApi.cpp
    engines/chromium/ChromiumDownloadRequest.cpp
    engines/chromium/ChromiumEngine.cpp
    engines/chromium/ChromiumPage.cpp
    engines/chromium/ChromiumPermissionRequest.cpp
    engines/engine-manager/EngineManager.cpp

    services/bookmarks/BookmarkService.cpp
    services/downloads/DownloadService.cpp
    services/history/HistoryService.cpp
    services/search/SearchService.cpp
    services/settings/SettingsService.cpp
)

add_library(kestrel_core STATIC ${KESTREL_CORE_SOURCES} ${KESTREL_CORE_HEADERS})

target_include_directories(kestrel_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(kestrel_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::Sql
        Qt6::WebEngineCore
    PRIVATE
        Qt6::WebEngineQuick
)

target_compile_options(kestrel_core PRIVATE -Wall -Wextra)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------

qt_add_executable(kestrel
    app/main.cpp
    resources.qrc
)

target_link_libraries(kestrel
    PRIVATE
        kestrel_core
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::WebEngineQuick
)

install(TARGETS kestrel RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Desktop integration. Everything the browser needs at runtime is embedded in
# the binary through resources.qrc; only the launcher, icon and license are
# installed alongside it.
install(FILES packaging/kestrel.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# GLib rejects a desktop entry whose Exec is not on PATH, which is common for
# per-user installs. Rewrite Exec to the absolute installed path at install
# time so the launcher works for any prefix ($HOME/.local, /usr/local, ...).
install(CODE "
    set(_kestrel_desktop \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/applications/kestrel.desktop\")
    if(EXISTS \"\${_kestrel_desktop}\")
        file(READ \"\${_kestrel_desktop}\" _kestrel_desktop_text)
        string(REPLACE \"Exec=kestrel\"
               \"Exec=\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/kestrel\"
               _kestrel_desktop_text \"\${_kestrel_desktop_text}\")
        file(WRITE \"\${_kestrel_desktop}\" \"\${_kestrel_desktop_text}\")
    endif()
")
install(FILES assets/icons/kestrel.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
foreach(KESTREL_ICON_SIZE 16 24 32 48 64 128 256 512)
    install(FILES assets/icons/png/kestrel-${KESTREL_ICON_SIZE}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${KESTREL_ICON_SIZE}x${KESTREL_ICON_SIZE}/apps
            RENAME kestrel.png)
endforeach()

install(FILES README.md INSTALL.md DEVELOPMENT.md CHANGELOG.md
              CONTRIBUTING.md LICENSE
        DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES docs/ARCHITECTURE.md docs/DESIGN-SYSTEM.md
              docs/GECKO-RESEARCH.md docs/PLUGIN-API.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR}/docs)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

option(KESTREL_BUILD_TESTS "Build the Kestrel test suite" ON)

if(KESTREL_BUILD_TESTS AND Qt6Test_FOUND)
    enable_testing()
    add_subdirectory(tests)
endif()
