# Tests of the application.
#
# The scripting tests start Python but no window, so they run anywhere,
# including CI machines without a display or a GPU.

add_executable(${APP_NAME}_scripting_test
    ScriptingTest.cpp
)

target_link_libraries(${APP_NAME}_scripting_test PRIVATE
    ${APP_NAME}_scripting
)

# The application's real script: catches a syntax error or a hook that no
# longer matches the bindings.
add_test(NAME scripting.app_script
    COMMAND ${APP_NAME}_scripting_test ${CMAKE_SOURCE_DIR}/scripts app
)

# Fixture scripts for the behaviour of the host bindings.
add_test(NAME scripting.bindings
    COMMAND ${APP_NAME}_scripting_test
        ${CMAKE_CURRENT_SOURCE_DIR}/scripts fixture
)

# Overview bounds and scan preparation need neither a window nor a GPU.
find_package(Python 3.9 REQUIRED COMPONENTS Interpreter)
add_executable(${APP_NAME}_building_view_test BuildingViewTest.cpp)
target_include_directories(${APP_NAME}_building_view_test PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)
add_test(NAME building.view COMMAND ${APP_NAME}_building_view_test)
add_test(NAME building.import
    COMMAND ${Python_EXECUTABLE} -m unittest discover
        -s ${CMAKE_CURRENT_SOURCE_DIR} -p test_import_building.py
)
add_test(NAME building.assets
    COMMAND ${Python_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_runtime_assets.py
        ${CMAKE_COMMAND}
)

# Surface plan geometry, input conversion and shared-scene interactions.
add_executable(${APP_NAME}_annotations_test AnnotationsTest.cpp
    ${CMAKE_SOURCE_DIR}/src/building/Annotations.cpp)
target_include_directories(${APP_NAME}_annotations_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_test(NAME building.annotations COMMAND ${APP_NAME}_annotations_test)
add_executable(${APP_NAME}_camera_tour_test CameraTourTest.cpp
    ${CMAKE_SOURCE_DIR}/src/building/CameraTour.cpp)
target_include_directories(${APP_NAME}_camera_tour_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_test(NAME building.camera_tour COMMAND ${APP_NAME}_camera_tour_test)
add_executable(${APP_NAME}_route_test RouteTest.cpp
    ${CMAKE_SOURCE_DIR}/src/building/Annotations.cpp)
target_include_directories(${APP_NAME}_route_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_test(NAME building.route COMMAND ${APP_NAME}_route_test)
# Exercise actual stroke mesh output with guillaume's pinned recording engine.
get_target_property(APP_GUILLAUME_SOURCE_DIRECTORY guillaume SOURCE_DIR)
add_executable(${APP_NAME}_route_visuals_test RouteVisualsTest.cpp)
target_include_directories(${APP_NAME}_route_visuals_test PRIVATE
    ${APP_GUILLAUME_SOURCE_DIRECTORY}/tests/headers)
target_link_libraries(${APP_NAME}_route_visuals_test PRIVATE ${APP_NAME}_core)
add_test(NAME building.route_visuals COMMAND ${APP_NAME}_route_visuals_test)
add_executable(${APP_NAME}_pointer_input_test PointerInputTest.cpp)
target_link_libraries(${APP_NAME}_pointer_input_test PRIVATE ${APP_NAME}_core)
add_test(NAME building.pointer COMMAND ${APP_NAME}_pointer_input_test)
add_executable(${APP_NAME}_annotation_scene_test AnnotationSceneTest.cpp)
target_link_libraries(${APP_NAME}_annotation_scene_test PRIVATE ${APP_NAME}_core)
add_test(NAME building.annotation_scene COMMAND ${APP_NAME}_annotation_scene_test
    WORKING_DIRECTORY $<TARGET_FILE_DIR:${APP_NAME}>)

# The tour of the mais runtime (platforms/desktop/ScriptingTour.cpp with
# scripts/features.py): one check per feature, without a window. It runs the
# application itself, from its runtime directory, where the scripts are
# copied.
add_test(NAME scripting.tour
    COMMAND ${APP_NAME} --scripting-tour
    WORKING_DIRECTORY $<TARGET_FILE_DIR:${APP_NAME}>
)
set_tests_properties(scripting.tour PROPERTIES
    PASS_REGULAR_EXPRESSION "all checks passed"
    TIMEOUT 120
)

# Opens the window, draws 120 frames and exits. Off by default because it
# needs a display and a Vulkan driver: -DAPP_ENABLE_GPU_TESTS=ON.
if(APP_ENABLE_GPU_TESTS)
    add_test(NAME app.smoke
        COMMAND ${APP_NAME}
        WORKING_DIRECTORY $<TARGET_FILE_DIR:${APP_NAME}>
    )
    set_tests_properties(app.smoke PROPERTIES
        ENVIRONMENT "GETTING_STARTED_MAX_FRAMES=120"
        PASS_REGULAR_EXPRESSION "app.py: stopped after 120 frames"
        TIMEOUT 120
    )
endif()

add_executable(${APP_NAME}_plan_archive_test PlanArchiveTest.cpp
    ${CMAKE_SOURCE_DIR}/src/building/PlanArchive.cpp
    ${CMAKE_SOURCE_DIR}/src/building/Annotations.cpp)
target_include_directories(${APP_NAME}_plan_archive_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_test(NAME building.plan_archive COMMAND ${APP_NAME}_plan_archive_test)

add_executable(${APP_NAME}_plan_files_scene_test PlanFilesSceneTest.cpp)
target_link_libraries(${APP_NAME}_plan_files_scene_test PRIVATE ${APP_NAME}_core)
add_test(NAME building.plan_files_scene COMMAND ${APP_NAME}_plan_files_scene_test
    WORKING_DIRECTORY $<TARGET_FILE_DIR:${APP_NAME}>)

add_executable(${APP_NAME}_headset_mode_test HeadsetModeTest.cpp)
target_include_directories(${APP_NAME}_headset_mode_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
add_test(NAME building.headset_mode COMMAND ${APP_NAME}_headset_mode_test)

add_executable(${APP_NAME}_editable_text_test EditableTextTest.cpp)
target_link_libraries(${APP_NAME}_editable_text_test PRIVATE ${APP_NAME}_core)
add_test(NAME ui.editable_text COMMAND ${APP_NAME}_editable_text_test)

add_executable(${APP_NAME}_desktop_text_input_test DesktopTextInputTest.cpp)
target_link_libraries(${APP_NAME}_desktop_text_input_test PRIVATE ${APP_NAME}_core)
add_test(NAME ui.desktop_text_input COMMAND ${APP_NAME}_desktop_text_input_test)
