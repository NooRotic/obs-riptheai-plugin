cmake_minimum_required(VERSION 3.16)
project(obs-riptheai-plugin VERSION 0.1.0 LANGUAGES C)

# ── OBS SDK paths ─────────────────────────────────────────────
# Headers: from deps/obs-sdk/include (extracted from OBS source)
# Libraries: from OBS install directory (need obs.lib or obs.dll)

# SDK headers (checked into deps/)
set(OBS_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/deps/obs-sdk/include")

# OBS install directory (for linking against obs.dll/obs-frontend-api.dll)
if(NOT DEFINED OBS_DIR)
  if(DEFINED ENV{OBS_DIR})
    set(OBS_DIR "$ENV{OBS_DIR}")
  else()
    set(OBS_DIR "C:/OBS/obs-studio")
  endif()
endif()

message(STATUS "OBS_DIR: ${OBS_DIR}")
message(STATUS "OBS_INCLUDE_DIR: ${OBS_INCLUDE_DIR}")

# OBS libraries — link against DLLs directly (no .lib needed with MSVC /link)
set(OBS_BIN_DIR "${OBS_DIR}/bin/64bit")

# ── Plugin target ─────────────────────────────────────────────
add_library(obs-riptheai-plugin MODULE
  src/plugin.c
  src/vendor.c
  src/health.c
  src/profiler.c
)

target_include_directories(obs-riptheai-plugin PRIVATE
  ${OBS_INCLUDE_DIR}
  ${CMAKE_SOURCE_DIR}/src
)

# Link against generated import libs (from deps/obs-libs/)
set(OBS_LIBS_DIR "${CMAKE_SOURCE_DIR}/deps/obs-libs")
target_link_directories(obs-riptheai-plugin PRIVATE ${OBS_LIBS_DIR})
target_link_libraries(obs-riptheai-plugin
  obs
  obs-frontend-api
)

# Output as .dll
set_target_properties(obs-riptheai-plugin PROPERTIES
  PREFIX ""
  OUTPUT_NAME "obs-riptheai-plugin"
  C_STANDARD 11
)

# ── Install (copies DLL to OBS plugin directory) ──────────────
install(TARGETS obs-riptheai-plugin
  LIBRARY DESTINATION "${OBS_DIR}/obs-plugins/64bit"
  RUNTIME DESTINATION "${OBS_DIR}/obs-plugins/64bit"
)
