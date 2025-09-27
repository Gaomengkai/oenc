cmake_minimum_required(VERSION 3.15)
project(SecureMessenger)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Include FetchContent module for downloading dependencies
include(FetchContent)

# Function to download pre-built libsodium for Windows
function(download_libsodium_windows)
    message(STATUS "Downloading pre-built libsodium for Windows...")
    
    # Download the pre-built Windows binaries - Updated to latest version
    set(LIBSODIUM_VERSION "1.0.20-RELEASE")
    set(LIBSODIUM_URL "https://github.com/jedisct1/libsodium/releases/download/${LIBSODIUM_VERSION}/libsodium-1.0.20-msvc.zip")
    set(LIBSODIUM_ZIP "${CMAKE_BINARY_DIR}/libsodium.zip")
    set(LIBSODIUM_DIR "${CMAKE_BINARY_DIR}/libsodium")
    
    if(NOT EXISTS ${LIBSODIUM_DIR})
        message(STATUS "Downloading libsodium from: ${LIBSODIUM_URL}")
        
        file(DOWNLOAD ${LIBSODIUM_URL} ${LIBSODIUM_ZIP}
             SHOW_PROGRESS
             STATUS DOWNLOAD_STATUS
             TIMEOUT 60)
        
        list(GET DOWNLOAD_STATUS 0 DOWNLOAD_CODE)
        if(DOWNLOAD_CODE EQUAL 0)
            message(STATUS "Download successful, extracting...")
            
            execute_process(
                COMMAND ${CMAKE_COMMAND} -E tar xzf ${LIBSODIUM_ZIP}
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
                RESULT_VARIABLE EXTRACT_RESULT
            )
            
            if(EXTRACT_RESULT EQUAL 0)
                message(STATUS "Extraction successful")
                
                # Determine architecture
                if(CMAKE_SIZEOF_VOID_P EQUAL 8)
                    set(ARCH_DIR "x64")
                else()
                    set(ARCH_DIR "Win32")
                endif()
                
                # Set paths for found libsodium - Updated paths for v1.0.20
                set(SODIUM_INCLUDE_DIR "${LIBSODIUM_DIR}/include" PARENT_SCOPE)
                if(CMAKE_BUILD_TYPE STREQUAL "Debug")
                    set(SODIUM_LIBRARY "${LIBSODIUM_DIR}/${ARCH_DIR}/Debug/v143/dynamic/libsodium.lib" PARENT_SCOPE)
                    set(SODIUM_DLL "${LIBSODIUM_DIR}/${ARCH_DIR}/Debug/v143/dynamic/libsodium.dll" PARENT_SCOPE)
                else()
                    set(SODIUM_LIBRARY "${LIBSODIUM_DIR}/${ARCH_DIR}/Release/v143/dynamic/libsodium.lib" PARENT_SCOPE)
                    set(SODIUM_DLL "${LIBSODIUM_DIR}/${ARCH_DIR}/Release/v143/dynamic/libsodium.dll" PARENT_SCOPE)
                endif()
                
                set(LIBSODIUM_DOWNLOADED TRUE PARENT_SCOPE)
                message(STATUS "libsodium ready at: ${LIBSODIUM_DIR}")
            else()
                message(WARNING "Failed to extract libsodium")
            endif()
            
            # Clean up zip file
            file(REMOVE ${LIBSODIUM_ZIP})
        else()
            list(GET DOWNLOAD_STATUS 1 ERROR_MESSAGE)
            message(WARNING "Failed to download libsodium: ${ERROR_MESSAGE}")
            message(STATUS "You can manually download from: ${LIBSODIUM_URL}")
        endif()
    else()
        message(STATUS "libsodium directory already exists, skipping download")
        set(LIBSODIUM_DOWNLOADED TRUE PARENT_SCOPE)
        
        # Determine architecture and set paths
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(ARCH_DIR "x64")
        else()
            set(ARCH_DIR "Win32")
        endif()
        
        set(SODIUM_INCLUDE_DIR "${LIBSODIUM_DIR}/include" PARENT_SCOPE)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(SODIUM_LIBRARY "${LIBSODIUM_DIR}/${ARCH_DIR}/Debug/v143/dynamic/libsodium.lib" PARENT_SCOPE)
            set(SODIUM_DLL "${LIBSODIUM_DIR}/${ARCH_DIR}/Debug/v143/dynamic/libsodium.dll" PARENT_SCOPE)
        else()
            set(SODIUM_LIBRARY "${LIBSODIUM_DIR}/${ARCH_DIR}/Release/v143/dynamic/libsodium.lib" PARENT_SCOPE)
            set(SODIUM_DLL "${LIBSODIUM_DIR}/${ARCH_DIR}/Release/v143/dynamic/libsodium.dll" PARENT_SCOPE)
        endif()
    endif()
endfunction()

# Function to download and build libsodium
function(download_libsodium)
    if(WIN32)
        download_libsodium_windows()
    else()
        message(STATUS "Downloading and building libsodium from source...")
        
        FetchContent_Declare(
            libsodium
            URL https://github.com/jedisct1/libsodium/releases/download/1.0.19/libsodium-1.0.19.tar.gz
            URL_HASH SHA256=018d79fe0a045cca07331d37bd0cb57b2e838c51bc48fd837a1472e50068bbea
        )
        
        FetchContent_GetProperties(libsodium)
        if(NOT libsodium_POPULATED)
            FetchContent_Populate(libsodium)
            
            # Configure and build libsodium on Unix systems
            execute_process(
                COMMAND ./configure --prefix=${CMAKE_BINARY_DIR}/libsodium_install
                WORKING_DIRECTORY ${libsodium_SOURCE_DIR}
                RESULT_VARIABLE CONFIGURE_RESULT
            )
            
            if(CONFIGURE_RESULT EQUAL 0)
                execute_process(
                    COMMAND make install
                    WORKING_DIRECTORY ${libsodium_SOURCE_DIR}
                    RESULT_VARIABLE MAKE_RESULT
                )
                
                if(MAKE_RESULT EQUAL 0)
                    set(SODIUM_INCLUDE_DIR "${CMAKE_BINARY_DIR}/libsodium_install/include" PARENT_SCOPE)
                    set(SODIUM_LIBRARY "${CMAKE_BINARY_DIR}/libsodium_install/lib/libsodium.a" PARENT_SCOPE)
                    set(LIBSODIUM_FOUND TRUE PARENT_SCOPE)
                endif()
            endif()
        endif()
    endif()
endfunction()

# Try to find libsodium using different methods
find_path(SODIUM_INCLUDE_DIR sodium.h
    HINTS
    ${CMAKE_PREFIX_PATH}/include
    $ENV{SODIUM_ROOT}/include
    $ENV{SODIUM_INCLUDE_DIR}
    "C:/libsodium/include"
    "C:/Program Files/libsodium/include"
    "D:/libsodium/include"
    ${CMAKE_BINARY_DIR}/libsodium_install/include
)

find_library(SODIUM_LIBRARY 
    NAMES sodium libsodium
    HINTS
    ${CMAKE_PREFIX_PATH}/lib
    $ENV{SODIUM_ROOT}/lib
    $ENV{SODIUM_LIBRARY}
    "C:/libsodium/lib"
    "C:/Program Files/libsodium/lib"  
    "D:/libsodium/lib"
    ${CMAKE_BINARY_DIR}/libsodium_install/lib
)

# If not found, try to download and build
if(NOT SODIUM_INCLUDE_DIR OR NOT SODIUM_LIBRARY)
    message(STATUS "libsodium not found in standard locations.")
    message(STATUS "Attempting to download and build libsodium...")
    
    # Try to download libsodium
    download_libsodium()
    
    # Re-check after download attempt
    if(WIN32 AND EXISTS "${CMAKE_BINARY_DIR}/libsodium/include/sodium.h")
        # Determine architecture
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(ARCH_DIR "x64")
        else()
            set(ARCH_DIR "Win32")
        endif()
        
        set(SODIUM_INCLUDE_DIR "${CMAKE_BINARY_DIR}/libsodium/include")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(SODIUM_LIBRARY "${CMAKE_BINARY_DIR}/libsodium/${ARCH_DIR}/Debug/v143/dynamic/libsodium.lib")
            set(SODIUM_DLL "${CMAKE_BINARY_DIR}/libsodium/${ARCH_DIR}/Debug/v143/dynamic/libsodium.dll")
        else()
            set(SODIUM_LIBRARY "${CMAKE_BINARY_DIR}/libsodium/${ARCH_DIR}/Release/v143/dynamic/libsodium.lib")
            set(SODIUM_DLL "${CMAKE_BINARY_DIR}/libsodium/${ARCH_DIR}/Release/v143/dynamic/libsodium.dll")
        endif()
        
        if(EXISTS ${SODIUM_LIBRARY})
            message(STATUS "Successfully downloaded and configured libsodium")
        endif()
    endif()
endif()

# Final check and fallback options
if(NOT SODIUM_INCLUDE_DIR OR NOT SODIUM_LIBRARY)
    message(STATUS "libsodium still not available after download attempt.")
    message(STATUS "Will build in mock mode (NOT SECURE)")
    message(STATUS "")
    message(STATUS "To use real cryptography:")
    message(STATUS "1. Install vcpkg and run: vcpkg install libsodium")
    message(STATUS "2. Download pre-built binaries from: https://github.com/jedisct1/libsodium/releases")
    message(STATUS "3. Set SODIUM_ROOT environment variable to libsodium installation path")
    message(STATUS "")
    
    # Create a simple test version without crypto
    set(SODIUM_INCLUDE_DIR "")
    set(SODIUM_LIBRARY "")
    add_definitions(-DNO_CRYPTO)
else()
    message(STATUS "Found libsodium:")
    message(STATUS "  Include: ${SODIUM_INCLUDE_DIR}")
    message(STATUS "  Library: ${SODIUM_LIBRARY}")
endif()

# Include directories
include_directories(include)
if(SODIUM_INCLUDE_DIR)
    include_directories(${SODIUM_INCLUDE_DIR})
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/crypto_engine.cpp
    src/main_window.cpp
    src/utils.cpp
)

# Headers
set(HEADERS
    include/crypto_engine.h
    include/main_window.h
    include/utils.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
if(SODIUM_LIBRARY)
    target_link_libraries(${PROJECT_NAME} ${SODIUM_LIBRARY})
    
    # Copy DLL to output directory on Windows
    if(WIN32 AND DEFINED SODIUM_DLL AND EXISTS ${SODIUM_DLL})
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${SODIUM_DLL}
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "Copying libsodium DLL to output directory"
        )
        message(STATUS "Will copy libsodium DLL: ${SODIUM_DLL}")
    endif()
endif()

target_link_libraries(${PROJECT_NAME} 
    user32
    gdi32
    comctl32
    shell32
    ole32
)

# Windows specific settings
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    
    # Enable Unicode support
    target_compile_definitions(${PROJECT_NAME} PRIVATE 
        UNICODE 
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()

# Compiler specific options
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()