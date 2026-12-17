add_library(libtanks STATIC)
add_library(tanks::libtanks ALIAS libtanks)

target_sources(libtanks
	PUBLIC
		FILE_SET HEADERS BASE_DIRS include FILES
			include/libtanks/collision.hpp
			include/libtanks/components.hpp
			include/libtanks/game.hpp
			include/libtanks/game_constants.hpp
			include/libtanks/geometry.hpp
			include/libtanks/player_input.hpp
			include/libtanks/systems.hpp
	PRIVATE
		src/game.cpp
		src/systems.cpp
)

target_include_directories(libtanks PUBLIC include)
target_compile_features(libtanks PUBLIC cxx_std_23)
target_link_libraries(libtanks PUBLIC My::ecs)

if(MSVC)
	target_compile_options(libtanks PRIVATE /W4 /WX)
else()
	target_compile_options(libtanks PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
 