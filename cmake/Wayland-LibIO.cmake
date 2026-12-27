if(CMAKE_SYSTEM_NAME STREQUAL "Linux")

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WAYLAND_CLIENT REQUIRED wayland-client)

    target_include_directories(${PROJECT_NAME}
            PRIVATE
            ${WAYLAND_CLIENT_INCLUDE_DIRS}
    )

    target_link_libraries(${PROJECT_NAME}
            PUBLIC
            ${WAYLAND_CLIENT_LIBRARIES}
    )
endif()