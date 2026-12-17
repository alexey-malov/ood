add_catch_tests(ecs_tests My::ecs)

target_sources(ecs_tests PRIVATE
  component_storage_tests.cpp
  entity_manager_tests.cpp
  entity_manager_benchmarks.cpp
  entity_map_benchmarks.cpp
  registry_tests.cpp
)

if(MSVC)
  target_compile_options(ecs_tests PRIVATE /W4 /WX)
else()
  target_compile_options(ecs_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
