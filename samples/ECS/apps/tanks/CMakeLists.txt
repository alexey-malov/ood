add_subdirectory(libtanks)
add_subdirectory(tanks_client)
add_subdirectory(tanks_srv)

if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
