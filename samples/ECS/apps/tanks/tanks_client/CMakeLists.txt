add_executable(tanks_client
	src/main.cpp
	src/input_controller.cpp
	src/input_controller.hpp
	src/render_system.cpp
	src/render_system.hpp
)

target_compile_features(tanks_client PRIVATE cxx_std_23)
target_link_libraries(tanks_client PRIVATE tanks::libtanks)

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)
target_link_libraries(tanks_client PRIVATE SFML::Graphics SFML::Window SFML::System)

# Автоматически копировать SFML .dll рядом с .exe при сборке (только Windows).
if(WIN32)
	add_custom_command(TARGET tanks_client POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_RUNTIME_DLLS:tanks_client>
			$<TARGET_FILE_DIR:tanks_client>
		COMMAND_EXPAND_LISTS
	)
endif()

if(MSVC)
	target_compile_options(tanks_client PRIVATE /W4 /WX)
else()
	target_compile_options(tanks_client PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
