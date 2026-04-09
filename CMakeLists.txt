cmake_minimum_required(VERSION 3.30.5)
project(WinGuider)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_PREFIX_PATH "D:\\Kits\\Qt\\6.10.1\\mingw_64")

find_package(Qt6 COMPONENTS Core Gui Widgets Network Concurrent REQUIRED)

# OpenSSL configuration
# Try to find OpenSSL, with support for custom paths via environment variables
if(DEFINED ENV{OPENSSL_ROOT_DIR})
    set(OPENSSL_ROOT_DIR $ENV{OPENSSL_ROOT_DIR})
    message(STATUS "Using OPENSSL_ROOT_DIR from environment: ${OPENSSL_ROOT_DIR}")
endif()

# For Windows, also check common installation paths
if(WIN32 AND NOT OPENSSL_ROOT_DIR)
    foreach(OPENSSL_PATH "C:/OpenSSL-Win64" "C:/OpenSSL-Win32" "D:/OpenSSL-Win64" "D:/OpenSSL-Win32" "C:/Program Files/OpenSSL" "C:/Program Files/OpenSSL-Win64")
        if(EXISTS "${OPENSSL_PATH}")
            set(OPENSSL_ROOT_DIR "${OPENSSL_PATH}")
            message(STATUS "Found OpenSSL at: ${OPENSSL_ROOT_DIR}")
            break()
        endif()
    endforeach()
endif()

if(OPENSSL_ROOT_DIR)
    set(OPENSSL_INCLUDE_DIR "${OPENSSL_ROOT_DIR}/include")
    
    # For Windows MSVC builds, check lib/VC/x64/MD directory first
    if(EXISTS "${OPENSSL_ROOT_DIR}/lib/VC/x64/MD/libcrypto.lib")
        set(OPENSSL_CRYPTO_LIBRARY "${OPENSSL_ROOT_DIR}/lib/VC/x64/MD/libcrypto.lib")
        set(OPENSSL_SSL_LIBRARY "${OPENSSL_ROOT_DIR}/lib/VC/x64/MD/libssl.lib")
        message(STATUS "Using MSVC 64-bit libraries from: ${OPENSSL_ROOT_DIR}/lib/VC/x64/MD")
    elseif(EXISTS "${OPENSSL_ROOT_DIR}/lib/libcrypto.lib")
        set(OPENSSL_CRYPTO_LIBRARY "${OPENSSL_ROOT_DIR}/lib/libcrypto.lib")
        set(OPENSSL_SSL_LIBRARY "${OPENSSL_ROOT_DIR}/lib/libssl.lib")
    elseif(EXISTS "${OPENSSL_ROOT_DIR}/lib/libcrypto.a")
        set(OPENSSL_CRYPTO_LIBRARY "${OPENSSL_ROOT_DIR}/lib/libcrypto.a")
        set(OPENSSL_SSL_LIBRARY "${OPENSSL_ROOT_DIR}/lib/libssl.a")
    else()
        message(FATAL_ERROR "OpenSSL libraries not found in ${OPENSSL_ROOT_DIR}/lib")
    endif()
    
    # Create imported libraries manually
    add_library(OpenSSL::Crypto UNKNOWN IMPORTED)
    set_target_properties(OpenSSL::Crypto PROPERTIES
        IMPORTED_LOCATION "${OPENSSL_CRYPTO_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
    )
    
    add_library(OpenSSL::SSL UNKNOWN IMPORTED)
    set_target_properties(OpenSSL::SSL PROPERTIES
        IMPORTED_LOCATION "${OPENSSL_SSL_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
    )
    target_link_libraries(OpenSSL::SSL INTERFACE OpenSSL::Crypto)
    
    set(OPENSSL_FOUND TRUE)
    message(STATUS "OpenSSL configured successfully: ${OPENSSL_INCLUDE_DIR}")
else()
    message(FATAL_ERROR "OPENSSL_ROOT_DIR is not set. Please set the environment variable OPENSSL_ROOT_DIR to your OpenSSL installation directory.")
endif()

find_program(LUPDATE_EXECUTABLE lupdate)
find_program(LRELEASE_EXECUTABLE lrelease)

set(EXPOSE_HEADER
        Core/Header/HttpService/AIService.h Core/Header/HttpService.h Core/Header/Language.h Core/Header/WinOperation.h Core/Header/ConversationManager.h
        UI/Header/ChatArea.h UI/Header/MessageView.h UI/Header/OperationArea.h
        UI/Header/MainWindow.h
        Theme/Header/ThemeManager.h
)
include_directories(UI/Header Core/Header Theme/Header)

set(WIN_OPERATION_CORE
        Core/WinOperation/basic_func.h Core/WinOperation/exceptions.h Core/WinOperation/framework.h
        Core/WinOperation/basic_func.cpp Core/WinOperation/exceptions.cpp Core/WinOperation/WinOperation.cpp
)
set(HTTP_SERVICE_CORE
        Core/HttpService/HttpService.cpp Core/HttpService/AIService/AIService.cpp
)
set(CONVERSATION_MANAGER_CORE
        Core/ConversationManager/ConversationManager.cpp
)
set(LANGUAGE_CORE
        Core/Language/Language.cpp
)
set(CORE
        ${WIN_OPERATION_CORE}
        ${HTTP_SERVICE_CORE}
        ${CONVERSATION_MANAGER_CORE}
        ${LANGUAGE_CORE}
)
set(TS_FILES
        Translation/zh_cn.ts
        Translation/en_us.ts
)
set(UI
        UI/MainWindow/MainWindow.cpp UI/MainWindow/MainWindow.ui
        UI/ChatArea/ChatArea.cpp UI/ChatArea/ChatArea.ui
        UI/MessageView/MessageView.cpp UI/MessageView/MessageView.ui
        UI/OperationArea/OperationArea.cpp UI/OperationArea/OperationArea.ui
)

set(THEME
        Theme/ThemeManager.cpp
        Theme/theme-light.json
        Theme/theme-dark.json
)

set(SOURCES ${EXPOSE_HEADER} ${CORE} ${UI} ${THEME})
add_executable(WinGuider
        Application.cpp
        ${SOURCES}
)
target_link_libraries(WinGuider
        Qt::Core Qt::Gui Qt::Widgets Qt::Network Qt::Concurrent
        OpenSSL::SSL OpenSSL::Crypto
)

foreach (ts_file ${TS_FILES})
    execute_process(
            COMMAND ${LUPDATE_EXECUTABLE} -recursive ${CMAKE_SOURCE_DIR} -ts ${CMAKE_SOURCE_DIR}/${ts_file}
    )
    execute_process(
            COMMAND ${LRELEASE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/${ts_file}
    )
endforeach ()

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(DEBUG_SUFFIX)
    if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set(DEBUG_SUFFIX "d")
    endif ()
    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()
    if (EXISTS "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
    endif ()
    foreach (QT_LIB Core Gui Widgets Network Concurrent)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/bin/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    endforeach (QT_LIB)
    
    # Copy OpenSSL DLLs
    if(OPENSSL_ROOT_DIR)
        if(EXISTS "${OPENSSL_ROOT_DIR}/bin/libssl-3-x64.dll")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    "${OPENSSL_ROOT_DIR}/bin/libssl-3-x64.dll"
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
        else()
            message(WARNING "OpenSSL DLLs not found at ${OPENSSL_ROOT_DIR}/bin")
        endif()
    endif()
    
    # Copy Qt TLS plugins
    if(EXISTS "${QT_INSTALL_PATH}/plugins/tls")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/tls/")
        file(GLOB TLS_PLUGINS "${QT_INSTALL_PATH}/plugins/tls/*.dll")
        foreach(TLS_PLUGIN ${TLS_PLUGINS})
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    "${TLS_PLUGIN}"
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/tls/")
        endforeach()
    endif()
endif ()
