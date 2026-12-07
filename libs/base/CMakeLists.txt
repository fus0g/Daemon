add_library(daemon_base STATIC)
target_sources(daemon_base
  PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} FILES
    json.cppm
    process.cppm
    util.cppm
  PRIVATE
    json.cpp
    process.cpp
    util.cpp)
target_link_libraries(daemon_base PUBLIC daemon_ui)   # re-exports the UI framework's UTF-8 / file / PNG helpers
target_link_libraries(daemon_base PRIVATE daemon_warnings)
