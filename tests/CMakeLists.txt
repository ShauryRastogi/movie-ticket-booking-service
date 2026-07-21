include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
# Prevent overriding the parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(booking_tests
    booking_service_test.cpp
)
target_link_libraries(booking_tests PRIVATE
    booking_lib
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(booking_tests)
