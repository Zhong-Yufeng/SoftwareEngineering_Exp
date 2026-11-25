# GUI 目标：由仓库根目录的 CMakeLists.txt 通过 add_subdirectory 纳入。
# 不要单独在此目录执行 cmake；所有目标共享根目录的 cshtp_core 静态库。

if(NOT TARGET cshtp_core)
    message(FATAL_ERROR "Build from the repository root: cmake -S . -B build")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_executable(cshtp_gui WIN32
    main.cpp
    AppContext.cpp
    Theme.cpp
    LoginWindow.cpp
    MainWindow.cpp
    Pages.cpp
)

target_include_directories(cshtp_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(cshtp_gui PRIVATE cshtp_core Qt6::Widgets)

if (MSVC)
    target_compile_options(cshtp_gui PRIVATE /utf-8 /W3)
    target_compile_definitions(cshtp_gui PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

set_target_properties(cshtp_gui PROPERTIES
    OUTPUT_NAME "CSHTP"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
