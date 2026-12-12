cmake_minimum_required(VERSION 3.24)
project(iiAudioProcessing VERSION 0.1.0 LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    if(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
        set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/SDK/iiAudioProcessing" CACHE PATH "Install prefix" FORCE)
    elseif(DEFINED ENV{USERPROFILE} AND NOT "$ENV{USERPROFILE}" STREQUAL "")
        set(CMAKE_INSTALL_PREFIX "$ENV{USERPROFILE}/.local/SDK/iiAudioProcessing" CACHE PATH "Install prefix" FORCE)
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
option(IIAUDIOPROCESSING_BUILD_PYTHON "Build the Python API" ${_python_default})
option(IIAUDIOPROCESSING_BUILD_EXAMPLE "Build example consumer" OFF)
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
add_library(iiAudioProcessing src/AudioProcessing.cpp)
add_library(iiAudioProcessing::iiAudioProcessing ALIAS iiAudioProcessing)
target_compile_features(iiAudioProcessing PUBLIC cxx_std_23)
target_include_directories(iiAudioProcessing PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iiAudioProcessing>)
target_link_libraries(iiAudioProcessing PUBLIC iiSDKCore::Contracts)
configure_file(src/AudioProcessing.h "${CMAKE_CURRENT_BINARY_DIR}/include/iiAudioProcessing/AudioProcessing.h" COPYONLY)
set_target_properties(iiAudioProcessing PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    VERSION ${PROJECT_VERSION} SOVERSION 0)
generate_export_header(iiAudioProcessing BASE_NAME IIAUDIOPROCESSING
    EXPORT_FILE_NAME "${CMAKE_CURRENT_BINARY_DIR}/include/iiAudioProcessing/Export.h")
if(NOT BUILD_SHARED_LIBS)
    target_compile_definitions(iiAudioProcessing PUBLIC IIAUDIOPROCESSING_STATIC_DEFINE)
endif()
if(MSVC)
    target_compile_options(iiAudioProcessing PRIVATE /W4 /permissive-)
else()
    target_compile_options(iiAudioProcessing PRIVATE -Wall -Wextra -Wpedantic)
endif()
set(_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/iiAudioProcessing")
install(TARGETS iiAudioProcessing EXPORT iiAudioProcessingTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES src/iiAudioProcessing DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iiAudioProcessing)
install(FILES src/AudioProcessing.h "${CMAKE_CURRENT_BINARY_DIR}/include/iiAudioProcessing/Export.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iiAudioProcessing)
install(EXPORT iiAudioProcessingTargets NAMESPACE iiAudioProcessing:: DESTINATION "${_package_dir}")
configure_package_config_file(cmake/iiAudioProcessingConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/iiAudioProcessingConfig.cmake" INSTALL_DESTINATION "${_package_dir}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/iiAudioProcessingConfigVersion.cmake"
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/iiAudioProcessingConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/iiAudioProcessingConfigVersion.cmake" DESTINATION "${_package_dir}")
install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/iiAudioProcessing)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/iiAudioProcessing/docs)
if(IIAUDIOPROCESSING_BUILD_PYTHON)
    find_package(Python3 COMPONENTS Interpreter Development.Module REQUIRED)
    Python3_add_library(iiAudioProcessingPython MODULE WITH_SOABI src/Python.cpp)
    target_compile_features(iiAudioProcessingPython PRIVATE cxx_std_23)
    target_include_directories(iiAudioProcessingPython PRIVATE third_party/pybind11/include)
    target_link_libraries(iiAudioProcessingPython PRIVATE iiAudioProcessing::iiAudioProcessing)
    set_target_properties(iiAudioProcessingPython PROPERTIES OUTPUT_NAME iiAudioProcessing)
    if(WIN32)
        set_target_properties(iiAudioProcessingPython PROPERTIES ARCHIVE_OUTPUT_NAME iiAudioProcessingPython PDB_NAME iiAudioProcessingPython)
    endif()
    if(APPLE)
        set_target_properties(iiAudioProcessingPython PROPERTIES INSTALL_RPATH "@loader_path/../..")
    elseif(UNIX)
        set_target_properties(iiAudioProcessingPython PROPERTIES INSTALL_RPATH "$ORIGIN/../..")
    endif()
    install(TARGETS iiAudioProcessingPython LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiAudioProcessing/python
        RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiAudioProcessing/python)
    if(WIN32 AND BUILD_SHARED_LIBS)
        install(FILES "$<TARGET_FILE:iiAudioProcessing>" DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiAudioProcessing/python)
    endif()
    install(FILES third_party/pybind11/LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/iiAudioProcessing/licenses RENAME pybind11-LICENSE)
endif()
if(IIAUDIOPROCESSING_BUILD_EXAMPLE)
    add_executable(iiAudioProcessingExample example/mix.cpp)
    target_link_libraries(iiAudioProcessingExample PRIVATE iiAudioProcessing::iiAudioProcessing)
endif()
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    if(WIN32)
        add_test(NAME iiAudioProcessing.windows_core_hint COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DBUILD_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
            "-DGENERATOR=${CMAKE_GENERATOR}" "-DCORE_PACKAGE=${iiSDKCore_DIR}"
            "-DTOOLCHAIN=${CMAKE_TOOLCHAIN_FILE}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/WindowsCoreHint.cmake")
    endif()
    add_test(NAME iiAudioProcessing.docs COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/sync_docs.py" --check)
    add_executable(iiAudioProcessingTest tests/AudioProcessingTest.cpp)
    target_link_libraries(iiAudioProcessingTest PRIVATE iiAudioProcessing::iiAudioProcessing)
    add_test(NAME iiAudioProcessing.core COMMAND iiAudioProcessingTest)
    add_test(NAME iiAudioProcessing.installed_consumers COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_ROOT=${CMAKE_CURRENT_BINARY_DIR}" "-DSOURCE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DMODULE_NAME=iiAudioProcessing" "-DCONFIGURATION=$<CONFIG>" "-DGENERATOR=${CMAKE_GENERATOR}"
        "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}" "-DCTEST=${CMAKE_CTEST_COMMAND}"
        "-DCORE_PACKAGE=${iiSDKCore_DIR}"
        "-DPYTHON_ENABLED=${IIAUDIOPROCESSING_BUILD_PYTHON}" "-DPYTHON_EXECUTABLE=${Python3_EXECUTABLE}"
        "-DSHARED_LIBRARY=$<BOOL:${BUILD_SHARED_LIBS}>"
        "-DLIBDIR=${CMAKE_INSTALL_LIBDIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/InstallConsumers.cmake")
    set_tests_properties(iiAudioProcessing.installed_consumers PROPERTIES TIMEOUT 180)
    if(IIAUDIOPROCESSING_BUILD_PYTHON)
        add_test(NAME iiAudioProcessing.python COMMAND "${CMAKE_COMMAND}" -E env
            "PYTHONPATH=$<TARGET_FILE_DIR:iiAudioProcessingPython>" "PYTHONDONTWRITEBYTECODE=1" "IISDK_EXPECT_SHARED=$<BOOL:${BUILD_SHARED_LIBS}>"
            "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/PythonTest.py")
    endif()
endif()
