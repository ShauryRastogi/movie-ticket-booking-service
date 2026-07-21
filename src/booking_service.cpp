#include "booking_service.h"
#include <algorithm>
#include <format>
#include <ranges>
#include <numeric>

BookingService::BookingService() : store_() {}

std::vector<Movie> BookingService::getAllMovies() const {
    return store_.getMovies();
}

std::vector<Theater> BookingService::getTheatersForMovie(int movieId) const {
    return store_.getTheatersForMovie(movieId);
}

std::vector<std::string> BookingService::getAvailableSeats(int movieId, int theaterId) const {
    const Screening* screening = store_.getScreening(movieId, theaterId);
    if (!screening) {
        return {};
    }

    std::vector<std::string> available;
    for (const auto& [seatId, booked] : screening->seats) {
        if (!booked) {
            available.push_back(seatId);
        }
    }
    return available;
}

BookingResult BookingService::bookSeats(int movieId, int theaterId,
                                        const std::vector<std::string>& seatIds) {
    if (seatIds.empty()) {
        return {false, "No seats specified."};
    }

    Screening* screening = store_.getScreening(movieId, theaterId);
    if (!screening) {
        return {false, "Invalid movie/theater combination."};
    }

    // Lock this specific screening for the duration of the booking attempt
    std::lock_guard<std::mutex> lock(getMutexForScreening(movieId, theaterId));

    // Validate all seats exist and are available before booking any
    for (const auto& seatId : seatIds) {
        if (!screening->seats.contains(seatId)) {
            return {false, std::format("Seat '{}' does not exist.", seatId)};
        }
        if (screening->seats.at(seatId)) {
            return {false, std::format("Seat '{}' is already booked.", seatId)};
        }
    }

    // All seats are valid and available — book them
    for (const auto& seatId : seatIds) {
        screening->seats[seatId] = true;
    }

    // Build confirmation message
    std::string joined;
    for (size_t i = 0; i < seatIds.size(); ++i) {
        if (i > 0) joined += ", ";
        joined += seatIds[i];
    }
    return {true, std::format("Successfully booked {} seat(s): {}", seatIds.size(), joined)};
}

std::mutex& BookingService::getMutexForScreening(int movieId, int theaterId) const {
    std::lock_guard<std::mutex> lock(mapMutex_);
    return screeningMutexes_[{movieId, theaterId}];
}
