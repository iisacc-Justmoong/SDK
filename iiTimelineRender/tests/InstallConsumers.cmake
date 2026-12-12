if(NOT DEFINED BUILD_ROOT OR NOT DEFINED SOURCE_ROOT OR NOT DEFINED MODULE_NAME)
    message(FATAL_ERROR "Missing consumer test paths")
endif()
set(stage "${BUILD_ROOT}/installed-consumer-prefix")
set(consumer_build "${BUILD_ROOT}/installed-consumer")
execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD_ROOT}" --config "${CONFIGURATION}" --prefix "${stage}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Stage installation failed: ${output}${errors}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=CMAKE_PREFIX_PATH --unset=CMAKE_INCLUDE_PATH
    --unset=CMAKE_LIBRARY_PATH --unset=LIBRARY_PATH --unset=DYLD_LIBRARY_PATH --unset=DYLD_FALLBACK_LIBRARY_PATH
    -- "${CMAKE_COMMAND}" -S "${SOURCE_ROOT}/tests/consumer" -B "${consumer_build}" -G "${GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${stage}" "-DiiSDKCore_DIR=${CORE_PACKAGE}" "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}" "-DCMAKE_BUILD_TYPE=${CONFIGURATION}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Installed C++ consumer configure failed: ${output}${errors}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${consumer_build}" --config "${CONFIGURATION}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Installed C++ consumer build failed: ${output}${errors}")
endif()
if(WIN32)
    get_filename_component(core_prefix "${CORE_PACKAGE}/../../.." ABSOLUTE)
    set(ENV{PATH} "${stage}/bin;${core_prefix}/bin;$ENV{PATH}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=DYLD_LIBRARY_PATH --unset=DYLD_FALLBACK_LIBRARY_PATH
    --unset=DYLD_FRAMEWORK_PATH --unset=LD_LIBRARY_PATH -- "${CTEST}" --test-dir "${consumer_build}"
    -C "${CONFIGURATION}" --output-on-failure RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Installed C++ consumer test failed: ${output}${errors}")
endif()
if(PYTHON_ENABLED)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=DYLD_LIBRARY_PATH --unset=DYLD_FALLBACK_LIBRARY_PATH
        --unset=DYLD_FRAMEWORK_PATH --unset=LD_LIBRARY_PATH "PYTHONPATH=${stage}/${LIBDIR}/${MODULE_NAME}/python"
        "PYTHONDONTWRITEBYTECODE=1" "IISDK_EXPECT_SHARED=${SHARED_LIBRARY}" -- "${PYTHON_EXECUTABLE}" -B "${SOURCE_ROOT}/tests/PythonTest.py"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Installed Python consumer failed: ${output}${errors}")
    endif()
endif()
