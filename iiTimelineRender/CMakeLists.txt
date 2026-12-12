cmake_minimum_required(VERSION 3.24)
project(iiTimelineRender VERSION 0.1.0 LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    if(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
        set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/SDK/iiTimelineRender" CACHE PATH "Install prefix" FORCE)
    elseif(DEFINED ENV{USERPROFILE} AND NOT "$ENV{USERPROFILE}" STREQUAL "")
        set(CMAKE_INSTALL_PREFIX "$ENV{USERPROFILE}/.local/SDK/iiTimelineRender" CACHE PATH "Install prefix" FORCE)
    else()
        message(FATAL_ERROR "Set CMAKE_INSTALL_PREFIX explicitly")
    endif()
endif()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(GenerateExportHeader)
include(CTest)
option(BUILD_SHARED_LIBS "Build a shared library" ON)
if(CMAKE_CROSSCOMPILING)
    set(_python_default OFF)
else()
    set(_python_default ON)
endif()
option(IITIMELINERENDER_BUILD_PYTHON "Build the Python API" ${_python_default})
option(IITIMELINERENDER_BUILD_EXAMPLE "Build example consumer" OFF)
set(_core_hints)
if(NOT CMAKE_CROSSCOMPILING)
    if(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
        file(TO_CMAKE_PATH "$ENV{HOME}" _core_home)
        list(APPEND _core_hints "${_core_home}/.local/SDK/iiSDKCore")
    elseif(DEFINED ENV{USERPROFILE} AND NOT "$ENV{USERPROFILE}" STREQUAL "")
        file(TO_CMAKE_PATH "$ENV{USERPROFILE}" _core_home)
        list(APPEND _core_hints "${_core_home}/.local/SDK/iiSDKCore")
    endif()
endif()
find_package(iiSDKCore CONFIG REQUIRED COMPONENTS Contracts HINTS ${_core_hints})
add_library(iiTimelineRender src/TimelineRender.cpp)
add_library(iiTimelineRender::iiTimelineRender ALIAS iiTimelineRender)
target_compile_features(iiTimelineRender PUBLIC cxx_std_23)
target_include_directories(iiTimelineRender PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iiTimelineRender>)
target_link_libraries(iiTimelineRender PUBLIC iiSDKCore::Contracts)
configure_file(src/TimelineRender.h "${CMAKE_CURRENT_BINARY_DIR}/include/iiTimelineRender/TimelineRender.h" COPYONLY)
set_target_properties(iiTimelineRender PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    VERSION ${PROJECT_VERSION} SOVERSION 0)
generate_export_header(iiTimelineRender BASE_NAME IITIMELINERENDER
    EXPORT_FILE_NAME "${CMAKE_CURRENT_BINARY_DIR}/include/iiTimelineRender/Export.h")
if(NOT BUILD_SHARED_LIBS)
    target_compile_definitions(iiTimelineRender PUBLIC IITIMELINERENDER_STATIC_DEFINE)
endif()
if(MSVC)
    target_compile_options(iiTimelineRender PRIVATE /W4 /permissive-)
else()
    target_compile_options(iiTimelineRender PRIVATE -Wall -Wextra -Wpedantic)
endif()
set(_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/iiTimelineRender")
install(TARGETS iiTimelineRender EXPORT iiTimelineRenderTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES src/iiTimelineRender DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iiTimelineRender)
install(FILES src/TimelineRender.h "${CMAKE_CURRENT_BINARY_DIR}/include/iiTimelineRender/Export.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iiTimelineRender)
install(EXPORT iiTimelineRenderTargets NAMESPACE iiTimelineRender:: DESTINATION "${_package_dir}")
configure_package_config_file(cmake/iiTimelineRenderConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/iiTimelineRenderConfig.cmake" INSTALL_DESTINATION "${_package_dir}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/iiTimelineRenderConfigVersion.cmake"
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/iiTimelineRenderConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/iiTimelineRenderConfigVersion.cmake" DESTINATION "${_package_dir}")
install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/iiTimelineRender)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/iiTimelineRender/docs)
if(IITIMELINERENDER_BUILD_PYTHON)
    find_package(Python3 COMPONENTS Interpreter Development.Module REQUIRED)
    Python3_add_library(iiTimelineRenderPython MODULE WITH_SOABI src/Python.cpp)
    target_compile_features(iiTimelineRenderPython PRIVATE cxx_std_23)
    target_include_directories(iiTimelineRenderPython PRIVATE third_party/pybind11/include)
    target_link_libraries(iiTimelineRenderPython PRIVATE iiTimelineRender::iiTimelineRender)
    set_target_properties(iiTimelineRenderPython PROPERTIES OUTPUT_NAME iiTimelineRender)
    if(WIN32)
        set_target_properties(iiTimelineRenderPython PROPERTIES ARCHIVE_OUTPUT_NAME iiTimelineRenderPython PDB_NAME iiTimelineRenderPython)
    endif()
    if(APPLE)
        set_target_properties(iiTimelineRenderPython PROPERTIES INSTALL_RPATH "@loader_path/../..")
    elseif(UNIX)
        set_target_properties(iiTimelineRenderPython PROPERTIES INSTALL_RPATH "$ORIGIN/../..")
    endif()
    install(TARGETS iiTimelineRenderPython LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTimelineRender/python
        RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTimelineRender/python)
    if(WIN32 AND BUILD_SHARED_LIBS)
        install(FILES "$<TARGET_FILE:iiTimelineRender>" DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTimelineRender/python)
    endif()
    install(FILES third_party/pybind11/LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/iiTimelineRender/licenses RENAME pybind11-LICENSE)
endif()
if(IITIMELINERENDER_BUILD_EXAMPLE)
    add_executable(iiTimelineRenderExample example/render.cpp)
    target_link_libraries(iiTimelineRenderExample PRIVATE iiTimelineRender::iiTimelineRender)
endif()
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    if(WIN32)
        add_test(NAME iiTimelineRender.windows_core_hint COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DBUILD_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
            "-DGENERATOR=${CMAKE_GENERATOR}" "-DCORE_PACKAGE=${iiSDKCore_DIR}"
            "-DTOOLCHAIN=${CMAKE_TOOLCHAIN_FILE}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/WindowsCoreHint.cmake")
    endif()
    add_test(NAME iiTimelineRender.docs COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/sync_docs.py" --check)
    add_executable(iiTimelineRenderTest tests/TimelineRenderTest.cpp)
    target_link_libraries(iiTimelineRenderTest PRIVATE iiTimelineRender::iiTimelineRender)
    add_test(NAME iiTimelineRender.core COMMAND iiTimelineRenderTest)
    add_test(NAME iiTimelineRender.installed_consumers COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_ROOT=${CMAKE_CURRENT_BINARY_DIR}" "-DSOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DMODULE_NAME=iiTimelineRender" "-DCONFIGURATION=$<CONFIG>" "-DGENERATOR=${CMAKE_GENERATOR}"
        "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}" "-DCTEST=${CMAKE_CTEST_COMMAND}"
        "-DCORE_PACKAGE=${iiSDKCore_DIR}"
        "-DPYTHON_ENABLED=${IITIMELINERENDER_BUILD_PYTHON}" "-DPYTHON_EXECUTABLE=${Python3_EXECUTABLE}"
        "-DSHARED_LIBRARY=$<BOOL:${BUILD_SHARED_LIBS}>"
        "-DLIBDIR=${CMAKE_INSTALL_LIBDIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/InstallConsumers.cmake")
    set_tests_properties(iiTimelineRender.installed_consumers PROPERTIES TIMEOUT 180)
    if(IITIMELINERENDER_BUILD_PYTHON)
        add_test(NAME iiTimelineRender.python COMMAND "${CMAKE_COMMAND}" -E env
            "PYTHONPATH=$<TARGET_FILE_DIR:iiTimelineRenderPython>" "PYTHONDONTWRITEBYTECODE=1" "IISDK_EXPECT_SHARED=$<BOOL:${BUILD_SHARED_LIBS}>"
            "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/PythonTest.py")
    endif()
endif()
