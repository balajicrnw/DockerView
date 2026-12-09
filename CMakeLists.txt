cmake_minimum_required(VERSION 3.21)

project(DockView VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Network Test)

qt_standard_project_setup(REQUIRES 6.2)
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(dockview
    src/main.cpp
    src/app/ClipboardHelper.h
    src/app/NotificationManager.h
    src/app/NotificationManager.cpp
    src/docker/DockerTypes.h
    src/docker/UnixSocketClient.h
    src/docker/UnixSocketClient.cpp
    src/docker/DockerApiClient.h
    src/docker/DockerApiClient.cpp
    src/services/SystemHealthService.h
    src/services/SystemHealthService.cpp
    src/services/ContainerService.h
    src/services/ContainerService.cpp
    src/services/StatsService.h
    src/services/StatsService.cpp
    src/services/LogStreamService.h
    src/services/LogStreamService.cpp
    src/services/ImageService.h
    src/services/ImageService.cpp
    src/services/VolumeService.h
    src/services/VolumeService.cpp
    src/services/NetworkService.h
    src/services/NetworkService.cpp
    src/services/ComposeService.h
    src/services/ComposeService.cpp
    src/services/ExecTerminalService.h
    src/services/ExecTerminalService.cpp
    src/models/ContainerListModel.h
    src/models/ContainerListModel.cpp
    src/models/DashboardViewModel.h
    src/models/DashboardViewModel.cpp
    src/models/LogListModel.h
    src/models/LogListModel.cpp
    src/models/ImageListModel.h
    src/models/ImageListModel.cpp
    src/models/VolumeListModel.h
    src/models/VolumeListModel.cpp
    src/models/NetworkListModel.h
    src/models/NetworkListModel.cpp
    src/models/ComposeProjectModel.h
    src/models/ComposeProjectModel.cpp
    src/models/TerminalViewModel.h
    src/models/TerminalViewModel.cpp
)

set_source_files_properties(src/qml/theme/Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(dockview
    URI DockView
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
        src/qml/theme/Theme.qml
        src/qml/components/Sidebar.qml
        src/qml/components/StatusBanner.qml
        src/qml/components/ToastHost.qml
        src/qml/components/ConfirmDialog.qml
        src/qml/components/EmptyState.qml
        src/qml/components/KpiCard.qml
        src/qml/components/InspectDrawer.qml
        src/qml/components/ActionButton.qml
        src/qml/pages/DashboardPage.qml
        src/qml/pages/ContainersPage.qml
        src/qml/pages/LogsPage.qml
        src/qml/pages/TerminalPage.qml
        src/qml/pages/ImagesPage.qml
        src/qml/pages/VolumesPage.qml
        src/qml/pages/NetworksPage.qml
        src/qml/pages/ComposePage.qml
)

target_include_directories(dockview PRIVATE src)

target_link_libraries(dockview
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
)

install(TARGETS dockview
    RUNTIME DESTINATION bin
)

install(FILES packaging/dockview.desktop
    DESTINATION share/applications
)

install(FILES packaging/icons/dockview.svg
    DESTINATION share/icons/hicolor/scalable/apps
)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "dockview")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "DockView <dockview@localhost>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Native Ubuntu Docker Engine Manager built with C++ and Qt 6")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "DockView")
set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6core6t64 | libqt6core6, libqt6gui6t64 | libqt6gui6, libqt6quick6, libqt6network6t64 | libqt6network6, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-window, qml6-module-qtquick-dialogs")
include(CPack)

enable_testing()
add_executable(dockview_smoke_test
    tests/smoke_test.cpp
)
target_link_libraries(dockview_smoke_test
    PRIVATE
        Qt6::Core
        Qt6::Test
)
add_test(NAME SmokeTest COMMAND dockview_smoke_test)

add_executable(dockview_http_parser_test
    tests/http_parser_test.cpp
    src/docker/UnixSocketClient.h
    src/docker/UnixSocketClient.cpp
)
target_include_directories(dockview_http_parser_test PRIVATE src)
target_link_libraries(dockview_http_parser_test
    PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Test
)
add_test(NAME HttpParserTest COMMAND dockview_http_parser_test)

add_executable(dockview_container_parser_test
    tests/container_parser_test.cpp
    src/services/ContainerService.h
    src/services/ContainerService.cpp
    src/docker/DockerApiClient.h
    src/docker/DockerApiClient.cpp
    src/docker/UnixSocketClient.h
    src/docker/UnixSocketClient.cpp
    src/app/NotificationManager.h
    src/app/NotificationManager.cpp
)
target_include_directories(dockview_container_parser_test PRIVATE src)
target_link_libraries(dockview_container_parser_test
    PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Test
)
add_test(NAME ContainerParserTest COMMAND dockview_container_parser_test)

add_executable(dockview_log_parser_test
    tests/log_parser_test.cpp
    src/services/LogStreamService.h
    src/services/LogStreamService.cpp
    src/models/LogListModel.h
    src/models/LogListModel.cpp
    src/docker/DockerApiClient.h
    src/docker/DockerApiClient.cpp
    src/docker/UnixSocketClient.h
    src/docker/UnixSocketClient.cpp
    src/app/NotificationManager.h
    src/app/NotificationManager.cpp
)
target_include_directories(dockview_log_parser_test PRIVATE src)
target_link_libraries(dockview_log_parser_test
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Test
)
add_test(NAME LogParserTest COMMAND dockview_log_parser_test)
