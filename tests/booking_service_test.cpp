#include <gtest/gtest.h>
#include "booking_service.h"

#include <thread>
#include <vector>
#include <atomic>
#include <algorithm>
#include <ranges>

class BookingServiceTest : public ::testing::Test {
protected:
    BookingService service;
};

// --- Movie listing tests ---

TEST_F(BookingServiceTest, GetAllMoviesReturnsNonEmpty) {
    auto movies = service.getAllMovies();
    EXPECT_FALSE(movies.empty());
    EXPECT_EQ(movies.size(), 5);
}

TEST_F(BookingServiceTest, MoviesHaveValidIds) {
    auto movies = service.getAllMovies();
    for (const auto& movie : movies) {
        EXPECT_GT(movie.id, 0);
        EXPECT_FALSE(movie.title.empty());
    }
}

// --- Theater listing tests ---

TEST_F(BookingServiceTest, GetTheatersForValidMovie) {
    auto theaters = service.getTheatersForMovie(1); // The Dark Knight
    EXPECT_FALSE(theaters.empty());
    EXPECT_EQ(theaters.size(), 3);
}

TEST_F(BookingServiceTest, GetTheatersForInvalidMovie) {
    auto theaters = service.getTheatersForMovie(999);
    EXPECT_TRUE(theaters.empty());
}

// --- Seat availability tests ---

TEST_F(BookingServiceTest, FreshScreeningHas20AvailableSeats) {
    auto seats = service.getAvailableSeats(1, 1);
    EXPECT_EQ(seats.size(), 20);
}

TEST_F(BookingServiceTest, InvalidScreeningReturnsNoSeats) {
    auto seats = service.getAvailableSeats(999, 999);
    EXPECT_TRUE(seats.empty());
}

TEST_F(BookingServiceTest, SeatsAreProperlyNamed) {
    auto seats = service.getAvailableSeats(1, 1);
    // Check that expected seats exist
    EXPECT_TRUE(std::ranges::find(seats, "a1") != seats.end());
    EXPECT_TRUE(std::ranges::find(seats, "e4") != seats.end());
    EXPECT_TRUE(std::ranges::find(seats, "c2") != seats.end());
}

// --- Booking tests ---

TEST_F(BookingServiceTest, BookSingleSeatSucceeds) {
    auto result = service.bookSeats(1, 1, {"a1"});
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.message.find("a1"), std::string::npos);
}

TEST_F(BookingServiceTest, BookMultipleSeatsSucceeds) {
    auto result = service.bookSeats(1, 2, {"a1", "a2", "a3"});
    EXPECT_TRUE(result.success);

    // Verify those seats are no longer available
    auto available = service.getAvailableSeats(1, 2);
    EXPECT_EQ(available.size(), 17);
    EXPECT_TRUE(std::ranges::find(available, "a1") == available.end());
    EXPECT_TRUE(std::ranges::find(available, "a2") == available.end());
    EXPECT_TRUE(std::ranges::find(available, "a3") == available.end());
}

TEST_F(BookingServiceTest, BookAlreadyBookedSeatFails) {
    service.bookSeats(2, 1, {"b2"});
    auto result = service.bookSeats(2, 1, {"b2"});
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.message.find("already booked"), std::string::npos);
}

TEST_F(BookingServiceTest, AtomicBookingNoPartialReservation) {
    // Book seat c1 first
    service.bookSeats(2, 3, {"c1"});

    // Try to book c1 + c2 together - should fail entirely
    auto result = service.bookSeats(2, 3, {"c1", "c2"});
    EXPECT_FALSE(result.success);

    // c2 should still be available (no partial booking happened)
    auto available = service.getAvailableSeats(2, 3);
    EXPECT_TRUE(std::ranges::find(available, "c2") != available.end());
}

TEST_F(BookingServiceTest, BookInvalidSeatFails) {
    auto result = service.bookSeats(1, 1, {"z9"});
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.message.find("does not exist"), std::string::npos);
}

TEST_F(BookingServiceTest, BookEmptySeatListFails) {
    auto result = service.bookSeats(1, 1, {});
    EXPECT_FALSE(result.success);
}

TEST_F(BookingServiceTest, BookInvalidScreeningFails) {
    auto result = service.bookSeats(999, 999, {"a1"});
    EXPECT_FALSE(result.success);
    EXPECT_NE(result.message.find("Invalid"), std::string::npos);
}

// --- Concurrency tests ---

TEST_F(BookingServiceTest, ConcurrentBookingSameSeatOnlyOneWins) {
    // Multiple threads try to book the same seat
    const int numThreads = 10;
    std::atomic<int> successCount{0};
    std::atomic<int> failCount{0};
    std::vector<std::thread> threads;

    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&]() {
            auto result = service.bookSeats(3, 2, {"d3"});
            if (result.success) {
                successCount++;
            } else {
                failCount++;
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(successCount.load(), 1);
    EXPECT_EQ(failCount.load(), numThreads - 1);
}

TEST_F(BookingServiceTest, ConcurrentBookingDifferentSeatsAllSucceed) {
    // Each thread books a different seat - all should succeed
    std::vector<std::string> seatIds = {"a1", "a2", "a3", "a4", "b1"};
    std::atomic<int> successCount{0};
    std::vector<std::thread> threads;

    for (const auto& seat : seatIds) {
        threads.emplace_back([&, seat]() {
            auto result = service.bookSeats(4, 1, {seat});
            if (result.success) {
                successCount++;
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(successCount.load(), static_cast<int>(seatIds.size()));

    // Verify all those seats are now booked
    auto available = service.getAvailableSeats(4, 1);
    EXPECT_EQ(available.size(), 15); // 20 - 5
}

TEST_F(BookingServiceTest, ConcurrentBookingDifferentScreeningsNoConflict) {
    // Booking same seat name in different screenings should both succeed
    std::atomic<int> successCount{0};
    std::vector<std::thread> threads;

    threads.emplace_back([&]() {
        auto result = service.bookSeats(4, 2, {"e1"});
        if (result.success) successCount++;
    });
    threads.emplace_back([&]() {
        auto result = service.bookSeats(4, 3, {"e1"});
        if (result.success) successCount++;
    });

    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(successCount.load(), 2);
}
