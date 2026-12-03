# Link a consumer to the public SDK target.
function(iiDocumentSession_use target)
  target_link_libraries(${target} PRIVATE iiDocumentSession::iiDocumentSession)
endfunction()
