cmake_minimum_required(VERSION 3.30.5)
project(WinGuider)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_PREFIX_PATH "D:\\Kits\\Qt\\6.10.1\\mingw_64")

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Network
        REQUIRED)
find_program(LUPDATE_EXECUTABLE lupdate)
find_program(LRELEASE_EXECUTABLE lrelease)

set(EXPOSE_HEADER
        Core/Header/HttpService/AIService.h Core/Header/HttpService.h Core/Header/Language.h Core/Header/WinOperation.h
        UI/Header/ChatArea.h UI/Header/MainWindow.h UI/Header/Preference.h UI/Header/Tools.h
        Theme/Header/ThemeManager.h
)
include_directories(UI/Header Core/Header Theme/Header)

set(WIN_OPERATION_CORE
        Core/WinOperation/basic_func.h Core/WinOperation/exceptions.h Core/WinOperation/framework.h
        Core/WinOperation/basic_func.cpp
        Core/WinOperation/WinOperation.cpp
)
set(HTTP_SERVICE_CORE
        Core/HttpService/HttpService.cpp Core/HttpService/AIService/AIService.cpp
)
set(LANGUAGE_CORE
        Core/Language/Language.cpp
)
set(CORE
        ${WIN_OPERATION_CORE}
        ${HTTP_SERVICE_CORE}
        ${LANGUAGE_CORE}
)
set(TS_FILES
        Translation/zh_cn.ts
        Translation/en_us.ts
)
set(UI
        UI/MainWindow/MainWindow.cpp UI/MainWindow/MainWindow.ui
        UI/ChatArea/ChatArea.cpp UI/ChatArea/ChatArea.ui
        UI/Tools/Tools.cpp UI/Tools/Tools.ui
        UI/Preference/Preference.cpp UI/Preference/Preference.ui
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
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Network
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
    foreach (QT_LIB Core Gui Widgets)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/bin/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    endforeach (QT_LIB)
endif ()
