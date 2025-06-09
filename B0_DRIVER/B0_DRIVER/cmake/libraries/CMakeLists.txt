cmake_minimum_required(VERSION 3.20)

enable_language(C ASM)


#Include path for user defined libraries
set(USR_Include_Dirs
    ${CMAKE_SOURCE_DIR}/Core/CLI/Inc
    ${CMAKE_SOURCE_DIR}/Core/CLI/Src
)

# User defined sources
set(USR_CLI_src
    ${CMAKE_SOURCE_DIR}/Core/CLI/src/cli.c
)

#Create overall user library
add_library(usr_lib INTERFACE)
target_include_directories(usr_lib INTERFACE ${USR_Include_Dirs})


# Create a CLI Library
add_library(cli OBJECT)
target_sources(cli PRIVATE ${USR_CLI_src})
target_link_libraries(cli PUBLIC usr_lib)


# Add sources to the project
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${USR_CLI_src})

#Link Directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
    ${USR_Include_Dirs}
    )

# Add lubraries to the project
target_link_libraries(${CMAKE_PROJECT_NAME}
    usr_lib
)

#Add the map file to the list of files to be removed with 'clean' target
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map)