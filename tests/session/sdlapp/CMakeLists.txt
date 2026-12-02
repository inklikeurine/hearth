# SPDX-License-Identifier: GPL-3.0-or-later

find_package(SDL3 REQUIRED CONFIG)

add_executable(hearth-sdlapp main.cpp)
target_link_libraries(hearth-sdlapp PRIVATE SDL3::SDL3)
