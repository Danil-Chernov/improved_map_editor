cmake_minimum_required(VERSION 3.19)
project(prebuild_map_editor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets LinguistTools)

qt_standard_project_setup()

qt_add_executable(prebuild_map_editor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    mapmodel.cpp
    mapmodel.h
    mapcanvas.cpp
    mapcanvas.h
)

qt_add_translations(
    TARGETS prebuild_map_editor
    TS_FILES prebuild_map_editor_ru_RU.ts
)

target_include_directories(prebuild_map_editor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(prebuild_map_editor
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS prebuild_map_editor
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET prebuild_map_editor
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
