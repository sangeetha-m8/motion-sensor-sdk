add_executable(msdk_tests
    test_msdk.c
    mock_i2c.c
)
target_include_directories(msdk_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(msdk_tests PRIVATE msdk)

if (MSVC)
    target_compile_options(msdk_tests PRIVATE /W4)
else()
    target_compile_options(msdk_tests PRIVATE -Wall -Wextra)
endif()

add_test(NAME msdk_unit_tests COMMAND msdk_tests)
