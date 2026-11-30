add_executable(test_lrcparser
    test_lrcparser.cpp
    ../src/lrcparser.cpp
    ../src/providers/lyricsprovider.cpp
)

target_include_directories(test_lrcparser PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(test_lrcparser PRIVATE
    Qt6::Core
    Qt6::Network
    Qt6::Test
)

add_test(NAME test_lrcparser COMMAND test_lrcparser)
