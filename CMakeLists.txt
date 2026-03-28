cmake_minimum_required(VERSION 3.16)
project(obs-riptheai-plugin VERSION 0.1.0 LANGUAGES C)

# ── Find OBS (libobs + obs-frontend-api) ─────────────────────
# Set OBS_DIR to your OBS Studio install/SDK path, e.g.:
#   cmake -DOBS_DIR="C:/Program Files/obs-studio" ..
# Or set it as an environment variable.

if(NOT DEFINED OBS_DIR)
  if(DEFINED ENV{OBS_DIR})
    set(OBS_DIR "$ENV{OBS_DIR}")
  else()
    # Default: typical OBS install on Windows
    set(OBS_DIR "C:/Program Files/obs-studio")
  endif()
endif()

message(STATUS "OBS_DIR: ${OBS_DIR}")

# OBS headers
set(OBS_INCLUDE_DIR "${OBS_DIR}/include")
if(NOT EXISTS "${OBS_INCLUDE_DIR}/obs-module.h")
  # Try SDK-style layout
  set(OBS_INCLUDE_DIR "${OBS_DIR}/include/obs")
endif()

# OBS libraries
set(OBS_LIB_DIR "${OBS_DIR}/lib")
if(NOT EXISTS "${OBS_LIB_DIR}/obs.lib")
  # Try bin directory (some installs put libs next to DLLs)
  set(OBS_LIB_DIR "${OBS_DIR}/bin/64bit")
endif()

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

# Link against OBS
target_link_directories(obs-riptheai-plugin PRIVATE ${OBS_LIB_DIR})
target_link_libraries(obs-riptheai-plugin
  obs
  obs-frontend-api
)

# Output as .dll (OBS loads plugins as shared libraries)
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
