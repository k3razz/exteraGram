cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED APP_VERSION OR APP_VERSION STREQUAL "")
    set(APP_VERSION "0.1.0")
endif()

project(exteraGramWindows VERSION ${APP_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Gui)

add_executable(exteraGram
    windows/src/main.cpp
    windows/src/AccountStore.cpp
    windows/src/AccountStore.h
    windows/src/TdLibClient.cpp
    windows/src/TdLibClient.h
    windows/src/WindowsSecretStore.cpp
    windows/src/WindowsSecretStore.h
    windows/src/TelegramLoginDialog.cpp
    windows/src/TelegramLoginDialog.h
    windows/src/MainWindow.cpp
    windows/src/MainWindow.h
    windows/src/PythonPluginHost.cpp
    windows/src/PythonPluginHost.h
    windows/src/MapPolicy.cpp
    windows/src/MapPolicy.h
    windows/src/LocationPreviewWidget.cpp
    windows/src/LocationPreviewWidget.h
)

target_link_libraries(exteraGram PRIVATE Qt6::Widgets)
target_include_directories(exteraGram PRIVATE windows/src)

if(MSVC)
    target_compile_options(exteraGram PRIVATE /W4 /permissive-)
else()
    target_compile_options(exteraGram PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

add_executable(MapPolicyTests
    windows/tests/MapPolicyTests.cpp
    windows/src/MapPolicy.cpp
    windows/src/MapPolicy.h
)
target_link_libraries(MapPolicyTests PRIVATE Qt6::Widgets)
target_include_directories(MapPolicyTests PRIVATE windows/src)
add_test(NAME MapPolicyTests COMMAND MapPolicyTests)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(
        NAME PythonPluginHostTests
        COMMAND ${Python3_EXECUTABLE} -m unittest discover
                -s ${CMAKE_SOURCE_DIR}/windows/plugins/tests
                -p test_plugin_host.py
    )
    set_tests_properties(PythonPluginHostTests PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_SOURCE_DIR}/windows/plugins/host"
    )
endif()

add_executable(AccountStoreTests
    windows/tests/AccountStoreTests.cpp
    windows/src/AccountStore.cpp
    windows/src/AccountStore.h
)
target_link_libraries(AccountStoreTests PRIVATE Qt6::Core)
target_include_directories(AccountStoreTests PRIVATE windows/src)
add_test(NAME AccountStoreTests COMMAND AccountStoreTests)

add_executable(TdLibClientTests
    windows/tests/TdLibClientTests.cpp
    windows/src/TdLibClient.cpp
    windows/src/TdLibClient.h
)
target_link_libraries(TdLibClientTests PRIVATE Qt6::Core Qt6::Gui)
target_include_directories(TdLibClientTests PRIVATE windows/src)
add_test(NAME TdLibClientTests COMMAND TdLibClientTests)

if(WIN32)
    target_link_libraries(exteraGram PRIVATE Crypt32)
endif()

add_executable(WindowsSecretStoreTests
    windows/tests/WindowsSecretStoreTests.cpp
    windows/src/WindowsSecretStore.cpp
    windows/src/WindowsSecretStore.h
)
target_link_libraries(WindowsSecretStoreTests PRIVATE Qt6::Core)
if(WIN32)
    target_link_libraries(WindowsSecretStoreTests PRIVATE Crypt32)
endif()
target_include_directories(WindowsSecretStoreTests PRIVATE windows/src)
add_test(NAME WindowsSecretStoreTests COMMAND WindowsSecretStoreTests)
