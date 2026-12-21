get_filename_component(openblink_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(openblink_sources
  "${openblink_root}/src/openblink.c"
  "${openblink_root}/src/protocol.c"
  "${openblink_root}/src/vm.c")
