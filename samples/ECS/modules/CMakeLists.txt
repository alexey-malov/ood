
add_executable(modules "modules.cpp")

# FILE_SET CXX_MODULES lets CMake track module interface dependencies correctly,
# ensuring .ixx files are compiled before any consumer translation unit.
target_sources(modules
  PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/mymodule.ixx"
)

target_compile_features(modules PRIVATE cxx_std_23)

# TODO: Add tests and install targets if needed.
