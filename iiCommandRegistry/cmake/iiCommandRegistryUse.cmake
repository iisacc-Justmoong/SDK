# Link a consumer to the public SDK target.
function(iiCommandRegistry_use target)
  target_link_libraries(${target} PRIVATE iiCommandRegistry::iiCommandRegistry)
endfunction()
