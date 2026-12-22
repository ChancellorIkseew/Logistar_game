add_executable(Logistar_tests
    flat_hash_map_test.cpp
    inplace_vector_test.cpp
    string_test.cpp
    fast_rand_test.cpp
    transit_test.cpp
    ../src/game/transit.cpp
    ../src/game/hspace_grid.cpp
    catch2/catch_amalgamated.cpp
)

target_include_directories(Logistar_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../libs/include"
)

add_test(NAME Logistar_tests COMMAND Logistar_tests)
