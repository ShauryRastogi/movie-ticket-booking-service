#include "data_store.h"
#include <format>
#include <ranges>
#include <algorithm>

DataStore::DataStore() {
    // Seed movies
    movies_ = {
        {1, "The Dark Knight"},
        {2, "Inception"},
        {3, "Interstellar"},
        {4, "Oppenheimer"},
        {5, "Dune: Part Two"}
    };

    // Seed theaters
    theaters_ = {
        {1, "IMAX Cinema Downtown"},
        {2, "Starlight Multiplex"},
        {3, "Grand Screen Palace"},
        {4, "City Central Cinemas"}
    };

    // Create screenings - each movie plays at a subset of theaters
    // Movie 1: The Dark Knight -> Theaters 1, 2, 3
    screenings_.push_back({1, 1, createSeatMap()});
    screenings_.push_back({1, 2, createSeatMap()});
    screenings_.push_back({1, 3, createSeatMap()});

    // Movie 2: Inception -> Theaters 1, 3, 4
    screenings_.push_back({2, 1, createSeatMap()});
    screenings_.push_back({2, 3, createSeatMap()});
    screenings_.push_back({2, 4, createSeatMap()});

    // Movie 3: Interstellar -> Theaters 2, 4
    screenings_.push_back({3, 2, createSeatMap()});
    screenings_.push_back({3, 4, createSeatMap()});

    // Movie 4: Oppenheimer -> Theaters 1, 2, 3, 4
    screenings_.push_back({4, 1, createSeatMap()});
    screenings_.push_back({4, 2, createSeatMap()});
    screenings_.push_back({4, 3, createSeatMap()});
    screenings_.push_back({4, 4, createSeatMap()});

    // Movie 5: Dune: Part Two -> Theaters 1, 3
    screenings_.push_back({5, 1, createSeatMap()});
    screenings_.push_back({5, 3, createSeatMap()});
}

const std::vector<Movie>& DataStore::getMovies() const {
    return movies_;
}

const std::vector<Theater>& DataStore::getTheaters() const {
    return theaters_;
}

std::vector<Theater> DataStore::getTheatersForMovie(int movieId) const {
    std::vector<Theater> result;
    for (const auto& screening : screenings_) {
        if (screening.movieId != movieId) continue;

        auto match = std::ranges::find_if(theaters_, [&](const Theater& t) {
            return t.id == screening.theaterId;
        });
        if (match != theaters_.end()) {
            result.push_back(*match);
        }
    }
    return result;
}

Screening* DataStore::getScreening(int movieId, int theaterId) {
    auto it = std::ranges::find_if(screenings_, [&](const Screening& s) {
        return s.movieId == movieId && s.theaterId == theaterId;
    });
    return it != screenings_.end() ? &(*it) : nullptr;
}

const Screening* DataStore::getScreening(int movieId, int theaterId) const {
    auto it = std::ranges::find_if(screenings_, [&](const Screening& s) {
        return s.movieId == movieId && s.theaterId == theaterId;
    });
    return it != screenings_.end() ? &(*it) : nullptr;
}

std::map<std::string, bool> DataStore::createSeatMap() {
    std::map<std::string, bool> seats;
    constexpr std::string_view rows = "abcde";
    for (char row : rows) {
        for (int col = 1; col <= 4; ++col) {
            std::string seatId = std::string(1, row) + std::to_string(col);
            seats[seatId] = false; // all seats start available
        }
    }
    return seats;
}
