cmake_minimum_required(VERSION 3.24)
project(iiTextServices VERSION 0.1.0 LANGUAGES CXX)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(BUILD_SHARED_LIBS "Build iiTextServices as a shared library" ON)
option(IITEXTSERVICES_BUILD_EXAMPLE "Build the example" OFF)
option(IITEXTSERVICES_BUILD_PYTHON "Build the Python API" ON)
find_package(iiSDKCore CONFIG REQUIRED COMPONENTS Contracts)
find_package(ICU REQUIRED COMPONENTS uc i18n)

add_library(iiTextServices src/TextServices.cpp src/TextServices.h)
add_library(iiTextServices::iiTextServices ALIAS iiTextServices)
target_compile_features(iiTextServices PUBLIC cxx_std_23)
target_include_directories(iiTextServices PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/ModuleImports>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iiTextServices>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iisdk>)
target_link_libraries(iiTextServices PRIVATE iiSDKCore::Contracts ICU::uc ICU::i18n)
target_compile_definitions(iiTextServices PUBLIC IISDK_IMPORT_IITEXTSERVICES_ALL=1)
set_target_properties(iiTextServices PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON WINDOWS_EXPORT_ALL_SYMBOLS ON)
if(MSVC)
    target_compile_options(iiTextServices PRIVATE /W4 /permissive-)
else()
    target_compile_options(iiTextServices PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(IITEXTSERVICES_BUILD_PYTHON)
    find_package(Python3 REQUIRED COMPONENTS Interpreter Development.Module)
    Python3_add_library(_iitextservices MODULE WITH_SOABI src/PythonTextServices.cpp)
    target_compile_features(_iitextservices PRIVATE cxx_std_23)
    target_link_libraries(_iitextservices PRIVATE iiTextServices::iiTextServices)
    if(APPLE)
        set_target_properties(_iitextservices PROPERTIES INSTALL_RPATH "@loader_path/../..")
    elseif(UNIX)
        set_target_properties(_iitextservices PROPERTIES INSTALL_RPATH "$ORIGIN/../..")
    endif()
    install(TARGETS _iitextservices LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTextServices/python
        RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTextServices/python)
    if(WIN32 AND BUILD_SHARED_LIBS)
        install(FILES $<TARGET_FILE:iiTextServices> DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTextServices/python)
    endif()
    install(FILES src/iiTextServices.py DESTINATION ${CMAKE_INSTALL_LIBDIR}/iiTextServices/python)
endif()

if(BUILD_TESTING)
    add_executable(iiTextServicesTests tests/TextServicesTests.cpp)
    target_link_libraries(iiTextServicesTests PRIVATE iiTextServices::iiTextServices)
    add_test(NAME iiTextServices.contract COMMAND iiTextServicesTests)
    if(IITEXTSERVICES_BUILD_PYTHON)
        add_test(NAME iiTextServices.python COMMAND ${CMAKE_COMMAND} -E env
            "PYTHONDONTWRITEBYTECODE=1" ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/TextServicesPythonTests.py
            ${CMAKE_CURRENT_SOURCE_DIR}/src $<TARGET_FILE_DIR:_iitextservices>)
    endif()
endif()
if(IITEXTSERVICES_BUILD_EXAMPLE)
    add_executable(iiTextServicesExample example/search.cpp)
    target_link_libraries(iiTextServicesExample PRIVATE iiTextServices::iiTextServices)
endif()

install(TARGETS iiTextServices EXPORT iiTextServicesTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/iiTextServices)
install(FILES src/TextServices.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iiTextServices)
install(FILES src/ModuleImports/iiTextServices DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iisdk)
install(EXPORT iiTextServicesTargets NAMESPACE iiTextServices:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/iiTextServices)
configure_package_config_file(cmake/iiTextServicesConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/iiTextServicesConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/iiTextServices)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/iiTextServicesConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/iiTextServicesConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/iiTextServicesConfigVersion.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/iiTextServices)
