find_package(Boost REQUIRED)

add_library(ecs INTERFACE)
add_library(My::ecs ALIAS ecs)

target_sources(ecs INTERFACE
  FILE_SET HEADERS BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} FILES
    "ecs.hpp"
    "entity.hpp"
    "entity_manager.hpp"
    "registry.hpp"
    "detail/component_storage.hpp"
)

# INTERFACE — потребитель наследует требование C++23.
target_compile_features(ecs INTERFACE cxx_std_23)
target_include_directories(ecs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ecs INTERFACE Boost::headers)

if(MSVC)
  target_compile_options(ecs INTERFACE /W4 /WX)
else()
  target_compile_options(ecs INTERFACE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
