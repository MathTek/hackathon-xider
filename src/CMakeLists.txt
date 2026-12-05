# Application code shared by every platform, in two libraries:
#
#   ${APP_NAME}_core       the scenes, the shared context and the frame
#                          helpers. It depends on guillaume only: no engine,
#                          no Python.
#   ${APP_NAME}_scripting  the adapter between a host and Python. The only
#                          code that includes pybind11. It is a library of its
#                          own so the tests can exercise the Python bindings
#                          without opening a window.
#
# The desktop build (root CMakeLists.txt) and the Android build
# (platforms/android/app/cpp/CMakeLists.txt) both add this directory.

add_library(${APP_NAME}_core STATIC
    AppContext.cpp
    Frame.cpp
    ui/EditableText.cpp
    ui/TextInput.cpp
    ui/BoundedTextField.cpp
    building/Annotations.cpp
    building/PlanArchive.cpp
    building/CameraTour.cpp
    building/PointerInput.cpp
    scenes/BuildingAnnotations.cpp
    scenes/InterventionPlanScene.cpp
    scenes/RouteVisuals.cpp
    scenes/RouteCamera.cpp
    scenes/HomeScene.cpp
    scenes/gallery/Page.cpp
    scenes/gallery/ButtonsPage.cpp
    scenes/gallery/SelectionPage.cpp
    scenes/gallery/TextPage.cpp
    scenes/gallery/ContainersPage.cpp
    scenes/gallery/ListsPage.cpp
    scenes/gallery/FeedbackPage.cpp
    scenes/gallery/NavigationPage.cpp
    scenes/gallery/DrawerPage.cpp
    scenes/gallery/MeshPage.cpp
    scenes/gallery/ThemePage.cpp
    scenes/gallery/StoragePage.cpp
    scenes/gallery/HackathonPage.cpp
)

target_include_directories(${APP_NAME}_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(${APP_NAME}_core
    PUBLIC
        guillaume
)

add_library(${APP_NAME}_scripting STATIC
    scripting/Scripting.cpp
)

target_include_directories(${APP_NAME}_scripting
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(${APP_NAME}_scripting
    PUBLIC
        mais
    PRIVATE
        pybind11::embed
)

# MSVC reports std::getenv (HomeScene.cpp) as unsafe, which APP_DEV_MODE
# turns into an error.
if(MSVC)
    target_compile_definitions(${APP_NAME}_core PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(APP_DEV_MODE)
    if(MSVC)
        target_compile_options(${APP_NAME}_core PRIVATE /W4 /WX)
    else()
        target_compile_options(${APP_NAME}_core PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Werror
        )
    endif()
endif()
