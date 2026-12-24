cmake_minimum_required(VERSION 3.20)
project(Lab5SmartPointers VERSION 1.0.0 LANGUAGES CXX)

option(LAB5_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(smart_pointers INTERFACE)
target_include_directories(smart_pointers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(smart_pointers INTERFACE cxx_std_20)

function(lab5_executable target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE smart_pointers)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
        if(LAB5_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

lab5_executable(lab5_demo src/main.cpp)
include(CTest)
if(BUILD_TESTING)
    lab5_executable(smart_ptr_tests tests/smart_ptr_tests.cpp)
    lab5_executable(allocation_failure_test tests/allocation_failure_test.cpp)
    # A new-expression may legally elide calls to a replaceable operator new.
    # Keep allocation fault injection observable in this isolated test only.
    if(MSVC)
        target_compile_options(allocation_failure_test PRIVATE /Od)
    else()
        target_compile_options(allocation_failure_test PRIVATE -O0)
    endif()
    add_test(NAME smart_ptr_tests COMMAND smart_ptr_tests)
    add_test(NAME allocation_failure_test COMMAND allocation_failure_test)
endif()

install(TARGETS lab5_demo RUNTIME DESTINATION bin)
install(FILES include/unique_ptr.hpp include/shared_ptr.hpp DESTINATION include)
set(CPACK_PACKAGE_NAME "Lab5SmartPointers")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_FILE_NAME "lab5-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
include(CPack)
