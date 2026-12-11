set(MODULE_TEST videoexport_test)
set(MODULE_TEST_DEF MUSE_TEST_REGISTER=1)
set(MODULE_TEST_SRC
    ${CMAKE_CURRENT_LIST_DIR}/videowriter_tests.cpp
)
set(MODULE_TEST_LINK iex_videoexport)
set(MODULE_TEST_DATA_ROOT ${CMAKE_CURRENT_LIST_DIR})
include(SetupGTest)
