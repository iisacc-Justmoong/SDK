# Publish the extensionless module entry as a relocatable usage requirement.
# Deferring registration lets CMake finish creating optional library targets.
function(_iisdk_ii3dprinting_module_imports)
  set(_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/ModuleImports")
  if(TARGET ii3DPrinting)
    target_include_directories(ii3DPrinting INTERFACE
      "$<BUILD_INTERFACE:${_root}>"
      "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iisdk>")
    target_compile_definitions(ii3DPrinting INTERFACE IISDK_IMPORT_II3DPRINTING_ALL=1)
    install(FILES "${_root}/ii3DPrinting" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/iisdk")
  endif()
endfunction()
cmake_language(DEFER CALL _iisdk_ii3dprinting_module_imports)
