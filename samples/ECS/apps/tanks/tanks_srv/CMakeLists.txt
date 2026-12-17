find_package(Boost REQUIRED)

add_executable(tanks_srv src/main.cpp)

target_compile_features(tanks_srv PRIVATE cxx_std_23)
target_link_libraries(tanks_srv PRIVATE tanks::libtanks Boost::headers)

# Boost.Asio — header-only, но при необходимости добавить:
# target_link_libraries(tanks_srv PRIVATE Boost::system)

if(MSVC)
	target_compile_options(tanks_srv PRIVATE /W4 /WX)
else()
	target_compile_options(tanks_srv PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
endif()
