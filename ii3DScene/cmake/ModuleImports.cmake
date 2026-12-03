# Publish the extensionless module entry as a relocatable usage requirement.
# Deferring registration lets CMake finish creating optional library targets.
function(_iisdk_ii3dscene_module_imports)
  set(_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/ModuleImports")
  if(TARGET ii3DScene)
    target_include_directories(ii3DScene INTERFACE
      "$<BUILD_INTERFACE:${_root}>"
      "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/iisdk>")
    target_compile_definitions(ii3DScene INTERFACE IISDK_IMPORT_II3DSCENE_ALL=1)
    install(FILES "${_root}/ii3DScene" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/iisdk")
  endif()
endfunction()
cmake_language(DEFER CALL _iisdk_ii3dscene_module_imports)
