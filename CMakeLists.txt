cmake_minimum_required(VERSION 3.27)

project(hdsa VERSION 0.1.21 LANGUAGES CXX C)

# If the user doesn't provide a build type, choose Debug by default
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

if(CMAKE_BUILD_TYPE)
    message("\nUsing configuraton generation with the ${CMAKE_BUILD_TYPE} configuration type!\n")
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY VALUE "${CMAKE_BUILD_TYPE}")
else()
    message("Defaulting to Debug build.\n")
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY VALUE "Debug")
endif()

# option(BUILD_SHARED_LIBS "Enable compilation of shared/dynamic libraries" OFF)
option(ENABLE_TESTING "Enable testing builds" OFF)

# C files to compile
set(HDSA_SOURCE_FILES
    src/c/common.c
    src/c/virtual_alloc.c
    src/c/arena_alloc.c
    src/c/stack_alloc.c
    src/c/list_alloc.c
    src/c/pool_alloc.c
    src/c/dynamic_array.c)


# Step to compile the library before the executable.
add_library(${PROJECT_NAME} STATIC ${HDSA_SOURCE_FILES})
# add_library(${PROJECT_NAME} SHARED ${HDSA_SOURCE_FILES}) # AKA "Dynamic", it's the one that builds .so libraries in Linux, .dylib in Mac and .dll in Windows. It is advised to export symbols.
# add_library(${PROJECT_NAME} MODULE ${HDSA_SOURCE_FILES}) # This one is like SHARED but linked at runtime, more info here: https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#module-libraries

set(HDSA_C_STANDARD 17)
set(HDSA_CXX_STANDARD 20)
set(HDSA_C_COMPILER gcc)
set(HDSA_CXX_COMPILER g++)
set(HDSA_STANDARD_REQUIRED ON)
set(HDSA_EXTENSIONS OFF)

set(HDSA_DEBUG_C_OPTIONS -v -ftime-report -fdiagnostics-color=always -m64 -O0 -g3 -Wall -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -pedantic-errors -Winline -std=c${HDSA_C_STANDARD})
set(HDSA_DEBUG_CXX_OPTIONS -ftime-report -fdiagnostics-color=always -m64 -O0 -g3 -Wall -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -Wpedantic -Winline -std=c++${HDSA_CXX_STANDARD})

set(HDSA_RELWITHDEBINFO_C_OPTIONS -v -ftime-report -fdiagnostics-color=always -m64 -Wall -O1 -g3 -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -Wpedantic -Winline -std=c${HDSA_C_STANDARD})
set(HDSA_RELWITHDEBINFO_CXX_OPTIONS -ftime-report -fdiagnostics-color=always -m64 -Wall -O1 -g3 -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -Wpedantic -Winline -std=c++${HDSA_CXX_STANDARD})

set(HDSA_RELEASE_C_OPTIONS -v -ftime-report -fdiagnostics-color=always -m64 -DHDSA_DISABLE_ASSERTS -O3 -g0 -Wall -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -Wpedantic -Winline -std=c${HDSA_C_STANDARD})
set(HDSA_RELEASE_CXX_OPTIONS -ftime-report -fdiagnostics-color=always -m64 -DHDSA_DISABLE_ASSERTS -O3 -g0 -Wall -Wextra -Wstrict-prototypes -Wconversion -Warith-conversion -Wsign-conversion -Wsign-compare -Wuninitialized -Wunused -Wunused-parameter -Wshadow -Wpedantic -Winline -std=c++${HDSA_CXX_STANDARD})

# Necessary for the installation directories to work, same thing for writing the configuration files to install
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# The directories were written with RUNTIME, LIBRARY and ARCHIVE to make sure all binaries go to the same folders
# More info here: https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#runtime-output-artifacts
set_target_properties(${PROJECT_NAME}
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin/debug/x64
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR}/bin/relwithdebinfo/x64
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin/release/x64
    LIBRARY_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin/debug/x64
    LIBRARY_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR}/bin/relwithdebinfo/x64
    LIBRARY_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin/release/x64
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin/debug/x64
    ARCHIVE_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR}/bin/relwithdebinfo/x64
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin/release/x64
    CMAKE_C_STANDARD ${HDSA_C_STANDARD}
    CMAKE_C_STANDARD_REQUIRED ${HDSA_STANDARD_REQUIRED}
    CMAKE_C_COMPILER ${HDSA_C_COMPILER} # gcc, clang or cl
    CMAKE_C_EXTENSIONS ${HDSA_EXTENSIONS}
    CMAKE_CXX_STANDARD ${HDSA_CXX_STANDARD}
    CMAKE_CXX_STANDARD_REQUIRED ${HDSA_STANDARD_REQUIRED}
    CMAKE_CXX_COMPILER ${HDSA_CXX_COMPILER} # g++, clang++ or cl
    CMAKE_CXX_EXTENSIONS ${HDSA_EXTENSIONS}
)

# get_target_property(INSTALL_LIBDIR ${PROJECT_NAME} CMAKE_INSTALL_LIBDIR)
# get_target_property(INSTALL_INCLUDEDIR ${PROJECT_NAME} CMAKE_INSTALL_INCLUDEDIR)
# get_target_property(INSTALL_BINDIR ${PROJECT_NAME} CMAKE_INSTALL_BINDIR)

if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_DEBUG_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_DEBUG_CXX_OPTIONS}>
    )
elseif (${CMAKE_BUILD_TYPE} STREQUAL "RelWithDebInfo")
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_RELWITHDEBINFO_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_RELWITHDEBINFO_CXX_OPTIONS}>
    )
else ()
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_RELEASE_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_RELEASE_CXX_OPTIONS}>
    )
endif()


target_include_directories(${PROJECT_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/..>
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

set(HDSA_VERSION ${PROJECT_VERSION})

# Directories and name for installation of the exports
install(TARGETS ${PROJECT_NAME}
    EXPORT ${PROJECT_NAME}_Exports
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        NAMELINK_SKIP
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(EXPORT ${PROJECT_NAME}_Exports
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
    NAMESPACE ${PROJECT_NAME}::
)

# Directories and name for installation of the library
install(TARGETS ${PROJECT_NAME}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        NAMELINK_ONLY
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Directory for the installed headers. DESTINATION for headers is a relative path
install(FILES
    src/c/asserts.h
    src/c/errors.h
    src/c/common.h
    src/c/allocator_interface.h
    src/c/virtual_alloc.h
    src/c/arena_alloc.h
    src/c/stack_alloc.h
    src/c/list_alloc.h
    src/c/pool_alloc.h
    src/c/dynamic_array.h
    src/c/allocators.h
    src/c/hdsa.h
    DESTINATION include
)

# Names and directories for the configuration files
configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.cmake.in"
    "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Now the version file
write_basic_package_version_file(
    "${PROJECT_NAME}ConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# Install the configuration files from previous steps
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)


#######################################################################################################


# Now, compile the executable and link it to the already compiled library.
add_executable(HDSA src/hdsa.c)
# add_executable(${PROJECT_NAME} src/hdsa.cpp)

set_target_properties(HDSA
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin/debug/x64
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR}/bin/relwithdebinfo/x64
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin/release/x64
    CMAKE_C_STANDARD ${HDSA_C_STANDARD}
    CMAKE_C_STANDARD_REQUIRED ${HDSA_STANDARD_REQUIRED}
    CMAKE_C_COMPILER ${HDSA_C_COMPILER} # gcc, clang or cl
    CMAKE_C_EXTENSIONS ${HDSA_EXTENSIONS}
    CMAKE_CXX_STANDARD ${HDSA_CXX_STANDARD}
    CMAKE_CXX_STANDARD_REQUIRED ${HDSA_STANDARD_REQUIRED}
    CMAKE_CXX_COMPILER ${HDSA_CXX_COMPILER} # g++, clang++ or cl
    CMAKE_CXX_EXTENSIONS ${HDSA_EXTENSIONS}
)

if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    target_compile_options(HDSA PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_DEBUG_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_DEBUG_CXX_OPTIONS}>
    )
elseif (${CMAKE_BUILD_TYPE} STREQUAL "RelWithDebInfo")
    target_compile_options(HDSA PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_RELWITHDEBINFO_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_RELWITHDEBINFO_CXX_OPTIONS}>
    )
else ()
    target_compile_options(HDSA PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${HDSA_RELEASE_C_OPTIONS}>
        $<$<COMPILE_LANGUAGE:CXX>:${HDSA_RELEASE_CXX_OPTIONS}>
    )
endif()

# Directory of the headers
target_include_directories(HDSA PRIVATE src/c)

# To link a library to a target, the target must know where the library is first.
target_link_directories(HDSA PRIVATE ${CMAKE_BINARY_DIR}/bin/${CMAKE_BUILD_TYPE}/x64)

# Step to link an already compiled library.
# The first name is the target's name, the second name is the library's name without prefixes nor sufixes.
target_link_libraries(HDSA ${PROJECT_NAME})

# Necessary for some C++ 23 and 26 features
# target_link_libraries(HDSA PUBLIC stdc++exp)
