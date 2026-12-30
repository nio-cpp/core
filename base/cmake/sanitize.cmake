# ASan and TSan cannot be in one binary, so one value picks one of them; UBSan goes with either
set(NIO_SANITIZE "OFF" CACHE STRING "Sanitizers for the library and tests: OFF, ADDRESS (ASan+LSan+UBSan), THREAD (TSan+UBSan)")
set(NIO_SANITIZE_ALLOWED_VALUES "OFF" "ADDRESS" "THREAD")
if(NOT NIO_SANITIZE IN_LIST NIO_SANITIZE_ALLOWED_VALUES)
    message(FATAL_ERROR "NIO_SANITIZE must be one of ${NIO_SANITIZE_ALLOWED_VALUES}, got '${NIO_SANITIZE}'")
endif()
if(NOT NIO_SANITIZE STREQUAL "OFF")
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "NIO_SANITIZE needs GCC or Clang, got '${CMAKE_CXX_COMPILER_ID}'")
    endif()
    string(TOLOWER "${NIO_SANITIZE}" NIO_SANITIZE_KIND)
    # Directory scope: the flags must stay out of the exported nio::core.
    # No recover: a UBSan report fails the test
    add_compile_options(-fsanitize=${NIO_SANITIZE_KIND},undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${NIO_SANITIZE_KIND},undefined)
endif()

message(STATUS "[nio-core] NIO_SANITIZE: ${NIO_SANITIZE}")
