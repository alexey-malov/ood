add_catch_tests(libtanks_tests tanks::libtanks)

target_sources(libtanks_tests PRIVATE
	collision_tests.cpp
	libtanks_tests.cpp
	systems_tests.cpp
)

if(MSVC)
	target_compile_options(libtanks_tests PRIVATE /W4 /WX)
else()
	target_compile_options(libtanks_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
