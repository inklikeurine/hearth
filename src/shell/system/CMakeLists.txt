# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt6 6.11 REQUIRED COMPONENTS DBus Network)

qt_add_library(hearth-system STATIC)
qt_add_qml_module(hearth-system
    URI Hearth.System
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Hearth/System
    SOURCES
        boxsettings.cpp
        boxsettings.h
        buses.cpp
        buses.h
        idlewatcher.cpp
        idlewatcher.h
        installer.cpp
        installer.h
        mediaplayers.cpp
        mediaplayers.h
        networksettings.cpp
        networksettings.h
        networkstate.cpp
        networkstate.h
        notifications.cpp
        notifications.h
        power.cpp
        power.h
        recovery.cpp
        recovery.h
        screensaverinhibits.cpp
        screensaverinhibits.h
        timeandlanguage.cpp
        timeandlanguage.h
        updates.cpp
        updates.h
        volume.cpp
        volume.h
)
target_compile_definitions(hearth-system PRIVATE HEARTH_VERSION="${PROJECT_VERSION}")
target_include_directories(hearth-system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(hearth-system PUBLIC Qt6::DBus Qt6::Network Qt6::Quick)
