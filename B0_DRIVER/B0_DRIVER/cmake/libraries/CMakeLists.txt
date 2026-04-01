cmake_minimum_required(VERSION 3.20)

enable_language(C ASM)

#Include path for user defined libraries
set(USR_Include_Dirs
    ${CMAKE_SOURCE_DIR}/Core/CLI/Inc
    ${CMAKE_SOURCE_DIR}/Core/CLI/Src
    ${CMAKE_SOURCE_DIR}/Core/Temp/Inc
    ${CMAKE_SOURCE_DIR}/Core/Temp/Src
    ${CMAKE_SOURCE_DIR}/Core/DAC
)

# User defined sources
#set(USR_CLI_Src
#    ${CMAKE_SOURCE_DIR}/Core/CLI/Src/cli.c
#)
set(USR_Temp_Src
    ${CMAKE_SOURCE_DIR}/Core/Temp/Src/temp_sense.c
    ${CMAKE_SOURCE_DIR}/Core/Temp/Inc/temp_sense.h
)

set(USR_DAC_Src
    ${CMAKE_SOURCE_DIR}/Core/DAC/DAC.c
    ${CMAKE_SOURCE_DIR}/Core/DAC/DAC.h
)

#Create overall user library
add_library(usr_lib INTERFACE)
target_include_directories(usr_lib INTERFACE ${USR_Include_Dirs})


# Create a CLI Library
#add_library(cli OBJECT)
#target_sources(cli PRIVATE ${USR_CLI_Src})
#target_link_libraries(cli PUBLIC usr_lib)

# Create a library for the temperature sensors
add_library (temp_sensor OBJECT)
target_sources(temp_sensor PRIVATE ${USR_Temp_Src})
target_link_libraries(temp_sensor PUBLIC usr_lib)

# Create library for DAC
add_library(DAC OBJECT)
target_sources(DAC PRIVATE ${USR_DAC_Src})
target_link_libraries(DAC PUBLIC usr_lib)

# Add sources to the project
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${USR_CLI_Src})
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${USR_Temp_Src})
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${USR_DAC_Src})

#Link Directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
    ${USR_Include_Dirs}
    ${USR_Temp_Src}
    ${USR_DAC_Src}
    )

# Add libraries to the project
target_link_libraries(${CMAKE_PROJECT_NAME}
    usr_lib
    stm32cubemx
    )

#Add the map file to the list of files to be removed with 'clean' target
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map)