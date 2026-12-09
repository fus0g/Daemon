cmake_minimum_required(VERSION 4.3)

# `import std;` is still gated behind an experimental flag in CMake 4.x.
# The value below is the gate for CMake 4.3 ("CxxImportStd") and has to be set
# before the first project() call.
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

project(daemon VERSION 0.21.0 LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message(FATAL_ERROR "Daemon is Linux-only (Wayland + Vulkan).")
endif()
if(NOT CMAKE_GENERATOR MATCHES "Ninja")
  message(FATAL_ERROR "C++ modules need a Ninja generator: cmake -G Ninja ...")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(PkgConfig REQUIRED)

# The window and renderer framework (Wayland, Vulkan, drawing, fonts, icons) is its own project, darksister:
# https://github.com/fus0g/darksister. Where it comes from, in this order:
#   -DDARKSISTER_SOURCE_DIR=<checkout>   a copy you are working on together with Daemon
#   third_party/darksister               a source tarball of Daemon carries the version it was built with
#   otherwise it is downloaded from GitHub (the tag below) when CMake configures
include(FetchContent)
set(DARKSISTER_SOURCE_DIR "" CACHE PATH "A checkout of darksister to build instead of downloading it")
if(DARKSISTER_SOURCE_DIR)
  set(FETCHCONTENT_SOURCE_DIR_DARKSISTER ${DARKSISTER_SOURCE_DIR})
elseif(EXISTS ${CMAKE_SOURCE_DIR}/third_party/darksister/CMakeLists.txt)
  set(FETCHCONTENT_SOURCE_DIR_DARKSISTER ${CMAKE_SOURCE_DIR}/third_party/darksister)
endif()
set(DARKSISTER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(DARKSISTER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(darksister GIT_REPOSITORY https://github.com/fus0g/darksister.git GIT_TAG v0.18.0)
FetchContent_MakeAvailable(darksister)

# Warning flags shared by every Daemon library.
add_library(daemon_warnings INTERFACE)
target_compile_options(daemon_warnings INTERFACE -Wall -Wextra -Wno-missing-field-initializers)

add_subdirectory(libs)      # base, text, services
add_subdirectory(app)       # the IDE: application library + `daemon` executable

enable_testing()
add_subdirectory(tests)

# Desktop integration (cmake --install build --prefix ~/.local)
install(FILES assets/daemon.svg DESTINATION share/icons/hicolor/scalable/apps)
foreach(px 48 64 128 256 512)
  install(FILES assets/icons/${px}x${px}/daemon.png DESTINATION share/icons/hicolor/${px}x${px}/apps)
endforeach()
install(FILES assets/daemon.desktop DESTINATION share/applications)
# The icon font: without it an installed copy has no icons.
install(FILES ${DARKSISTER_ICON_FONT} DESTINATION share/daemon)
install(FILES ${darksister_SOURCE_DIR}/third_party/fonts/LICENSE-materialdesignicons.txt DESTINATION share/doc/daemon)
# The integrated terminal's own shell: fish (fetched by tools/fetch-fish.sh) with Daemon's theme.
install(FILES share/shell/daemon.fish DESTINATION share/daemon/shell)
# Nerd Fonts (fetched by tools/fetch-fonts.sh): code fonts and the icon symbols.
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/nerdfonts/SymbolsNerdFontMono-Regular.ttf)
  install(DIRECTORY ${CMAKE_SOURCE_DIR}/third_party/nerdfonts/ DESTINATION share/daemon/fonts)
else()
  message(STATUS "Nerd Fonts not fetched (tools/fetch-fonts.sh): installs will use system fonts")
endif()
set(DAEMON_FISH_DIR ${CMAKE_SOURCE_DIR}/third_party/fish/${CMAKE_SYSTEM_PROCESSOR})
if(EXISTS ${DAEMON_FISH_DIR}/fish)
  install(PROGRAMS ${DAEMON_FISH_DIR}/fish DESTINATION lib/daemon/shell)
  install(FILES ${DAEMON_FISH_DIR}/COPYING ${DAEMON_FISH_DIR}/license.rst ${DAEMON_FISH_DIR}/SOURCE DESTINATION share/doc/daemon/fish)
else()
  message(STATUS "fish not fetched (tools/fetch-fish.sh): installs will use the system shell in the terminal")
endif()

# Distribution packages -> dist/  (cmake --build build --target package-deb | package-rpm | packages)
foreach(fmt deb rpm)
  add_custom_target(package-${fmt}
    COMMAND ${PROJECT_SOURCE_DIR}/tools/package.sh ${fmt}
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR} USES_TERMINAL VERBATIM
    COMMENT "Building the ${fmt} package")
endforeach()
add_custom_target(packages
  COMMAND ${PROJECT_SOURCE_DIR}/tools/package.sh all
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR} USES_TERMINAL VERBATIM
  COMMENT "Building deb and rpm packages")
