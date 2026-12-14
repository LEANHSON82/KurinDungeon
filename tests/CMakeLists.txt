file(GLOB_RECURSE RULE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/gameLayer/cards/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/characters/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/combat/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/data/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/events/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/language/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/map/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/relics/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/run/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/save/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/gameLayer/settings/*.cpp"
)

add_library(kurin_rules STATIC ${RULE_SOURCES} bot.cpp testHelpers.cpp)
target_compile_features(kurin_rules PUBLIC cxx_std_17)
target_include_directories(kurin_rules PUBLIC "${CMAKE_SOURCE_DIR}/src/gameLayer" "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(kurin_rules SYSTEM PUBLIC "${CMAKE_SOURCE_DIR}/thirdparty")
target_link_libraries(kurin_rules PUBLIC raylib)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kurin_rules PUBLIC -Wall -Wextra -Wshadow -Wpedantic)
    if(KURIN_WERROR)
        target_compile_options(kurin_rules PUBLIC -Werror)
    endif()
endif()

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*Tests.cpp")
add_executable(kurin_tests testMain.cpp ${TEST_SOURCES})
target_link_libraries(kurin_tests PRIVATE kurin_rules)
add_test(NAME kurin_tests COMMAND kurin_tests)

add_executable(kurin_balance balanceReport.cpp)
target_link_libraries(kurin_balance PRIVATE kurin_rules)

add_custom_target(copy_test_data ALL
    COMMAND ${CMAKE_COMMAND} -E ${KURIN_COPY_DIRECTORY}
        "${CMAKE_SOURCE_DIR}/resources/data"
        "$<TARGET_FILE_DIR:kurin_tests>/resources/data"
)
add_dependencies(copy_test_data kurin_tests kurin_balance)
