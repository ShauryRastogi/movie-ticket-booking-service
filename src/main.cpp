#include "booking_service.h"

#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <format>
#include <limits>
#include <algorithm>
#include <ranges>

static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            clearInput();
            return value;
        }
        std::cout << "Invalid input. Please enter a number.\n";
        clearInput();
    }
}

static std::vector<std::string> parseSeatInput(const std::string& input) {
    std::vector<std::string> seats;
    std::istringstream stream(input);
    std::string token;
    while (std::getline(stream, token, ',')) {
        // Trim whitespace
        size_t start = token.find_first_not_of(" \t");
        size_t end = token.find_last_not_of(" \t");
        if (start != std::string::npos) {
            seats.push_back(token.substr(start, end - start + 1));
        }
    }
    return seats;
}

static void displaySeats(const std::vector<std::string>& available) {
    std::cout << std::format("\n  Available seats ({}/20):\n", available.size());
    std::cout << "  ┌─────────────────────────┐\n";
    std::cout << "  │       [ SCREEN ]        │\n";
    std::cout << "  ├─────────────────────────┤\n";

    constexpr std::string_view rows = "abcde";
    for (char row : rows) {
        std::cout << "  │  " << row << ": ";
        for (int col = 1; col <= 4; ++col) {
            auto seatId = std::format("{}{}", row, col);
            bool isAvailable = std::ranges::find(available, seatId) != available.end();
            if (isAvailable) {
                std::cout << "[" << seatId << "] ";
            } else {
                std::cout << " XX  ";
            }
        }
        std::cout << "│\n";
    }
    std::cout << "  └─────────────────────────┘\n";
    std::cout << "  (XX = booked)\n\n";
}

int main() {
    BookingService service;

    std::cout << "╔══════════════════════════════════════╗\n";
    std::cout << "║   Movie Ticket Booking System        ║\n";
    std::cout << "╚══════════════════════════════════════╝\n\n";

    while (true) {
        // Step 1: Show all movies
        std::cout << "--- Now Playing ---\n";
        auto movies = service.getAllMovies();
        for (const auto& movie : movies) {
            std::cout << "  " << movie.id << ". " << movie.title << "\n";
        }
        std::cout << "  0. Exit\n";

        int movieChoice = readInt("\nSelect a movie (number): ");
        if (movieChoice == 0) {
            std::cout << "Thank you for using the booking system. Goodbye!\n";
            break;
        }

        // Validate movie choice
        bool validMovie = std::ranges::any_of(movies, [&](const Movie& m) {
            return m.id == movieChoice;
        });
        if (!validMovie) {
            std::cout << "Invalid movie selection. Try again.\n\n";
            continue;
        }

        // Step 2: Show theaters for selected movie
        auto theaters = service.getTheatersForMovie(movieChoice);
        if (theaters.empty()) {
            std::cout << "No theaters showing this movie.\n\n";
            continue;
        }

        std::cout << "\n--- Theaters showing this movie ---\n";
        for (const auto& theater : theaters) {
            std::cout << "  " << theater.id << ". " << theater.name << "\n";
        }
        std::cout << "  0. Back to movies\n";

        int theaterChoice = readInt("\nSelect a theater (number): ");
        if (theaterChoice == 0) {
            std::cout << "\n";
            continue;
        }

        // Validate theater choice
        bool validTheater = std::ranges::any_of(theaters, [&](const Theater& t) {
            return t.id == theaterChoice;
        });
        if (!validTheater) {
            std::cout << "Invalid theater selection. Try again.\n\n";
            continue;
        }

        // Step 3: Show available seats
        auto available = service.getAvailableSeats(movieChoice, theaterChoice);
        if (available.empty()) {
            std::cout << "This screening is fully booked!\n\n";
            continue;
        }

        displaySeats(available);

        // Step 4: Book seats
        std::cout << "Enter seat(s) to book (comma-separated, e.g. a1,a2,b3): ";
        std::string seatInput;
        std::getline(std::cin, seatInput);

        if (seatInput.empty()) {
            std::cout << "No seats entered. Returning to menu.\n\n";
            continue;
        }

        auto seatIds = parseSeatInput(seatInput);
        if (seatIds.empty()) {
            std::cout << "Could not parse seat input. Try again.\n\n";
            continue;
        }

        auto result = service.bookSeats(movieChoice, theaterChoice, seatIds);
        if (result.success) {
            std::cout << "\n✓ " << result.message << "\n\n";
        } else {
            std::cout << "\n✗ Booking failed: " << result.message << "\n\n";
        }
    }

    return 0;
}
