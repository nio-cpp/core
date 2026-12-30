# Runs in the consumer after the nio::core::base target is loaded: log definitions (level, source location)
include("${CMAKE_CURRENT_LIST_DIR}/nio-core-log-defs.cmake")
nio_log_apply(nio::core::base)
