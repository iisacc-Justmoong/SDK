# Publish the extensionless module entry as a relocatable usage requirement.
# Deferring registration lets CMake finish creating optional library targets.
function(_iisdk_ii3drender_module_imports)
  set(_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/ModuleImports")
  if(TARGET ii3DRender)
    target_include_directories(ii3DRender INTERFACE
      "$<BUILD_INTERFACE:${_root}>"
      "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iisdk>")
    target_compile_definitions(ii3DRender INTERFACE IISDK_IMPORT_II3DRENDER_ALL=1)
    install(FILES "${_root}/ii3DRender" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/iisdk")
  endif()
endfunction()
cmake_language(DEFER CALL _iisdk_ii3drender_module_imports)
