cmake_minimum_required(VERSION 3.14)
project(TicketBookingService VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Main library (shared between app and tests)
add_library(booking_lib
    src/data_store.cpp
    src/booking_service.cpp
)
target_include_directories(booking_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Main executable
add_executable(ticket_booking src/main.cpp)
target_link_libraries(ticket_booking PRIVATE booking_lib)

# Platform-specific threading
find_package(Threads REQUIRED)
target_link_libraries(booking_lib PUBLIC Threads::Threads)

# Tests (opt-in via -DBUILD_TESTS=ON)
option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Doxygen documentation (opt-in via -DBUILD_DOCS=ON)
option(BUILD_DOCS "Build Doxygen documentation" OFF)
if(BUILD_DOCS)
    find_package(Doxygen REQUIRED)
    doxygen_add_docs(docs
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        COMMENT "Generating API documentation"
    )
endif()
