add_executable(axonix_tests
  test_settings_engine.cpp
  mock_adapter.cpp
)
target_include_directories(axonix_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(axonix_tests PRIVATE axonix_core)
add_test(NAME axonix_tests COMMAND axonix_tests)
