set(options "-DiiSDKCore_DIR=${CORE_PACKAGE}" "-DBUILD_TESTING=OFF"
    "-DIIAUDIOPROCESSING_BUILD_PYTHON=OFF" "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_INSTALL_PREFIX=${BUILD_ROOT}/windows-hint-stage")
if(TOOLCHAIN)
    list(APPEND options "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_ROOT}" -B "${BUILD_ROOT}/windows-hint"
    -G "${GENERATOR}" ${options} RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Windows SDK hint configure failed: ${output}${errors}")
endif()
