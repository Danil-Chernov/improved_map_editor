cmake_minimum_required(VERSION 3.19)
project(prebuild_map_editor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets LinguistTools)

qt_standard_project_setup()

# --- core: domain model, no Qt Widgets, unit tested without a GUI ---
qt_add_library(prebuild_map_core STATIC
    core/mapgeometry.cpp
    core/mapgeometry.h
    core/defender.h
    core/building.h
    core/startpoint.h
    core/city.h
    core/buildingslot.h
    core/resourceslot.h
    core/defendervariant.h
    core/symmetrymodel.cpp
    core/symmetrymodel.h
    core/mapproject.cpp
    core/mapproject.h
    core/buildingcatalog.cpp
    core/buildingcatalog.h
    core/defendercatalog.cpp
    core/defendercatalog.h
    core/difficultymodel.cpp
    core/difficultymodel.h
    core/terrainstylecatalog.cpp
    core/terrainstylecatalog.h
    core/terrainlayer.h
    core/terrainmodel.cpp
    core/terrainmodel.h
    core/resourcepatch.h
    core/placementrule.h
    core/placementrulegenerator.cpp
    core/placementrulegenerator.h
    core/timoniumtemplate.cpp
    core/timoniumtemplate.h
    core/mapxmlwriter.cpp
    core/mapxmlwriter.h
    core/tgawriter.cpp
    core/tgawriter.h
    core/terrainheightfield.cpp
    core/terrainheightfield.h
    core/terrainminimap.cpp
    core/terrainminimap.h
)

target_link_libraries(prebuild_map_core PUBLIC Qt::Core Qt::Gui)

target_include_directories(prebuild_map_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# --- application ---
qt_add_executable(prebuild_map_editor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    mapcanvas.cpp
    mapcanvas.h
    terraincanvas.cpp
    terraincanvas.h
    defendervariantdialog.cpp
    defendervariantdialog.h
    defendervariantdialog.ui
    guardassigndialog.cpp
    guardassigndialog.h
    guardassigndialog.ui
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
        prebuild_map_core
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

# --- tests ---
option(BUILD_TESTING "Build the unit tests" ON)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()

    qt_add_executable(tst_symmetrymodel tests/tst_symmetrymodel.cpp)
    target_link_libraries(tst_symmetrymodel PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_symmetrymodel COMMAND tst_symmetrymodel)

    qt_add_executable(tst_mapproject tests/tst_mapproject.cpp)
    target_link_libraries(tst_mapproject PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_mapproject COMMAND tst_mapproject)

    qt_add_executable(tst_difficultymodel tests/tst_difficultymodel.cpp)
    target_link_libraries(tst_difficultymodel PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_difficultymodel COMMAND tst_difficultymodel)

    qt_add_executable(tst_mapxmlwriter tests/tst_mapxmlwriter.cpp)
    target_link_libraries(tst_mapxmlwriter PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_mapxmlwriter COMMAND tst_mapxmlwriter)

    qt_add_executable(tst_placementrulegenerator tests/tst_placementrulegenerator.cpp)
    target_link_libraries(tst_placementrulegenerator PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_placementrulegenerator COMMAND tst_placementrulegenerator)

    qt_add_executable(tst_terrainmodel tests/tst_terrainmodel.cpp)
    target_link_libraries(tst_terrainmodel PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_terrainmodel COMMAND tst_terrainmodel)

    qt_add_executable(tst_terrainheightfield tests/tst_terrainheightfield.cpp)
    target_link_libraries(tst_terrainheightfield PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_terrainheightfield COMMAND tst_terrainheightfield)

    qt_add_executable(tst_terrainminimap tests/tst_terrainminimap.cpp)
    target_link_libraries(tst_terrainminimap PRIVATE Qt::Test prebuild_map_core)
    add_test(NAME tst_terrainminimap COMMAND tst_terrainminimap)

    qt_add_executable(tst_terraincanvas
        tests/tst_terraincanvas.cpp
        terraincanvas.cpp
        terraincanvas.h
    )
    target_link_libraries(tst_terraincanvas PRIVATE Qt::Test Qt::Widgets prebuild_map_core)
    add_test(NAME tst_terraincanvas COMMAND tst_terraincanvas)
endif()
