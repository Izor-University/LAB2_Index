# Prefer the local Qt SDK when building with MinGW.
set(local_sdk "${PROJECT_SOURCE_DIR}/build-qt-sdk/mingw64")
if(MINGW AND EXISTS "${local_sdk}/lib/cmake/Qt6")
    list(PREPEND CMAKE_PREFIX_PATH "${local_sdk}")
endif()
find_package(Qt6 6.4 QUIET COMPONENTS Widgets Concurrent)
if(NOT Qt6_FOUND)
    message(STATUS "Lab2Qt skipped. Set CMAKE_PREFIX_PATH to a Qt 6 installation to enable it.")
    return()
endif()

add_executable(Lab2Qt WIN32 main.cpp Window.cpp Students.cpp Dialogs.cpp Indexes.cpp Comparison.cpp
               ../ui/GuiModel.cpp)
target_include_directories(Lab2Qt PRIVATE ../ui)
target_link_libraries(Lab2Qt PRIVATE LabCore Qt6::Widgets Qt6::Concurrent)
EnableWarnings(Lab2Qt)
if(MINGW)
    # Use MinGW's main() for both the CLion and MSYS2 toolchains.
    set_target_properties(Lab2Qt PROPERTIES QT_NO_ENTRYPOINT TRUE)
endif()
qt_add_resources(Lab2Qt "theme" PREFIX "/" FILES theme.qss down.xpm up.xpm)
if(WIN32)
    target_sources(Lab2Qt PRIVATE ../ui/IndexLab.rc)
    if(EXISTS "${local_sdk}/../runtime" AND Qt6_DIR MATCHES "build-qt-sdk")
        add_custom_command(TARGET Lab2Qt POST_BUILD COMMAND ${CMAKE_COMMAND} -E
            copy_directory "${local_sdk}/../runtime" "$<TARGET_FILE_DIR:Lab2Qt>")
    endif()
endif()
