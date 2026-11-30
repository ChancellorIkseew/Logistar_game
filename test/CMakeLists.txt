add_executable(Logistar_tests
    string_test.cpp
    flat_hash_map_test.cpp
    catch2/catch_amalgamated.cpp
)

target_include_directories(Logistar_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../libs/include"
)

add_test(NAME Logistar_tests COMMAND Logistar_tests)
