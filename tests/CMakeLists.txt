# Unit tests. Run them all with `ctest --test-dir build` (or the Testing view in VS Code).

function(px_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    # No screen needed: Qt draws into memory ("offscreen"), so the tests run in CI too.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

# Each test links only the layer it tests, so the engine's tests prove the engine
# needs nothing from above it.
px_test(test_engine pxengine)
px_test(test_model pxmodel)
px_test(test_render pxrender)

# The layer rule, checked on every run: no file includes from a layer to its right.
add_test(NAME check_layers
         COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR}/src -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckLayers.cmake)
