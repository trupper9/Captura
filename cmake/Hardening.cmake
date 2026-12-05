# Warnings, hardening and sanitizers for one target.
#
# Usage:
#   include(cmake/Hardening.cmake)
#   apply_project_rules(my_target)
#
# Options:
#   -DPROJECT_SANITIZERS=ON   AddressSanitizer + UndefinedBehaviorSanitizer (Debug / CI)
#   -DPROJECT_TSAN=ON         ThreadSanitizer (separate build, not with PROJECT_SANITIZERS)

option(PROJECT_SANITIZERS "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(PROJECT_TSAN "Build with ThreadSanitizer" OFF)

set(MSVC_WARNINGS
    /W4 /WX /permissive- /utf-8 /Zc:__cplusplus /external:anglebrackets /external:W0)

set(COMMON_WARNINGS
    -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion -Wnon-virtual-dtor
    -Wold-style-cast -Wcast-align -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion
    -Wformat=2 -Wimplicit-fallthrough)

set(GCC_WARNINGS
    -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wuseless-cast)

set(CLANG_WARNINGS
    -Wdangling -Wreturn-stack-address -Wthread-safety)

set(UNIX_HARDENING_COMPILE
    -fstack-protector-strong
    $<$<CONFIG:Release,RelWithDebInfo>:-D_FORTIFY_SOURCE=3>
    -D_GLIBCXX_ASSERTIONS)

set(UNIX_HARDENING_LINK
    -pie -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now)

set(MSVC_HARDENING_COMPILE /sdl /guard:cf)
set(MSVC_HARDENING_LINK /guard:cf /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT)

function(apply_msvc_rules target)
    # Only the C++ compiler takes these flags; the resource compiler (rc.exe) rejects them.
    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${MSVC_WARNINGS};${MSVC_HARDENING_COMPILE}>")
    target_link_options(${target} PRIVATE ${MSVC_HARDENING_LINK})

    if(PROJECT_SANITIZERS)
        target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/fsanitize=address;/Zi>")
        # ASan cannot use incremental linking; without this the linker warns on every Debug build.
        target_link_options(${target} PRIVATE /INCREMENTAL:NO)
    endif()
endfunction()

function(apply_unix_rules target)
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_compile_options(${target} PRIVATE ${COMMON_WARNINGS} ${UNIX_HARDENING_COMPILE})
    target_link_options(${target} PRIVATE ${UNIX_HARDENING_LINK})

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE ${GCC_WARNINGS})
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(${target} PRIVATE ${CLANG_WARNINGS})
    endif()

    if(PROJECT_SANITIZERS)
        set(SANITIZER_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer -g)
        target_compile_options(${target} PRIVATE ${SANITIZER_FLAGS})
        target_link_options(${target} PRIVATE ${SANITIZER_FLAGS})
    endif()

    if(PROJECT_TSAN)
        set(TSAN_FLAGS -fsanitize=thread -fno-omit-frame-pointer -g)
        target_compile_options(${target} PRIVATE ${TSAN_FLAGS})
        target_link_options(${target} PRIVATE ${TSAN_FLAGS})
    endif()
endfunction()

function(apply_project_rules target)
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)

    if(MSVC)
        apply_msvc_rules(${target})
        return()
    endif()

    apply_unix_rules(${target})
endfunction()
