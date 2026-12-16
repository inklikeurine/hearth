# SPDX-License-Identifier: GPL-3.0-or-later

# The rules only. The service that runs them as root, and the real ProfileBox,
# aren't built yet.
qt_add_library(hearth-profiles STATIC
    profilebox.h
    profilerules.cpp
    profilerules.h
)
target_include_directories(hearth-profiles PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(hearth-profiles PUBLIC Qt6::Core)
