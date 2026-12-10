function(collect_project_targets directory output)
    get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
    foreach(child IN LISTS children)
        collect_project_targets("${child}" child_targets)
        list(APPEND targets ${child_targets})
    endforeach()
    set(${output} "${targets}" PARENT_SCOPE)
endfunction()

function(register_architecture_test)
    collect_project_targets("${CMAKE_CURRENT_SOURCE_DIR}" all_targets)
    set(checked_targets "")
    set(graph "")
    foreach(target IN LISTS all_targets)
        get_target_property(kind "${target}" TYPE)
        if(kind STREQUAL "UTILITY")
            continue()
        endif()

        list(APPEND checked_targets "${target}")
        set(direct "$<TARGET_GENEX_EVAL:${target},$<TARGET_PROPERTY:${target},LINK_LIBRARIES>>")
        set(interface "$<TARGET_GENEX_EVAL:${target},$<TARGET_PROPERTY:${target},INTERFACE_LINK_LIBRARIES>>")
        string(APPEND graph "set(actual_${target} [==[${direct};${interface}]==])\n")
    endforeach()
    string(APPEND graph "set(checked_targets [==[${checked_targets}]==])\n")

    set(graph_file "${CMAKE_CURRENT_BINARY_DIR}/architecture-$<CONFIG>.cmake")
    file(GENERATE OUTPUT "${graph_file}" CONTENT "${graph}")
    add_test(NAME architecture
        COMMAND "${CMAKE_COMMAND}"
                "-DGRAPH_FILE=${graph_file}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/check-architecture.cmake")
endfunction()

# Read the targets after all declarations in CMakeLists.txt have run.
cmake_language(DEFER CALL register_architecture_test)
