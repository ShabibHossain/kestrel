# ---------------------------------------------------------------------------
# Kestrel test suite
#
# Tests exercise the real services against temporary databases and the bundled
# data files. Nothing here mocks the desktop shell; engine tests use a small
# in-process fake engine so tab behavior is deterministic and headless.
# ---------------------------------------------------------------------------

set(KESTREL_DATA_DIR "${PROJECT_SOURCE_DIR}/data")

function(kestrel_add_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE kestrel_core Qt6::Test)
    target_compile_definitions(${name} PRIVATE
        KESTREL_TEST_DATA_DIR="${KESTREL_DATA_DIR}"
    )
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

kestrel_add_test(tst_addressresolver
    unit/tst_addressresolver.cpp
)

kestrel_add_test(tst_settings
    unit/tst_settings.cpp
)

kestrel_add_test(tst_search
    unit/tst_search.cpp
)

kestrel_add_test(tst_customization
    unit/tst_customization.cpp
)

kestrel_add_test(tst_tabs
    unit/tst_tabs.cpp
    unit/fake_engine.h
)
