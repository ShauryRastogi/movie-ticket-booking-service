#ifndef BOOKING_SERVICE_H
#define BOOKING_SERVICE_H

/**
 * @file booking_service.h
 * @brief Public API for movie ticket booking.
 *
 * This is the primary consumer-facing interface. All methods are thread-safe.
 */

#include "models.h"
#include "data_store.h"

#include <vector>
#include <string>
#include <mutex>
#include <map>
#include <utility>

/**
 * @brief Thread-safe service for browsing movies and booking seats.
 *
 * @par Thread Safety
 * All public methods are safe to call concurrently from multiple threads.
 * Booking operations use per-screening mutexes to prevent overbooking
 * while allowing concurrent bookings to different screenings.
 *
 * @par Booking Semantics
 * Bookings are atomic: if any requested seat is unavailable, the entire
 * request is rejected. No partial bookings occur.
 *
 * @par Example
 * @code
 *   BookingService service;
 *   auto movies = service.getAllMovies();
 *   auto theaters = service.getTheatersForMovie(movies[0].id);
 *   auto seats = service.getAvailableSeats(movies[0].id, theaters[0].id);
 *   auto result = service.bookSeats(movies[0].id, theaters[0].id, {"a1", "a2"});
 * @endcode
 */
class BookingService {
public:
    BookingService();

    /** @brief Returns all currently playing movies. */
    std::vector<Movie> getAllMovies() const;

    /**
     * @brief Returns all theaters showing a given movie.
     * @param movieId The movie to look up.
     * @return List of theaters; empty if movieId is invalid.
     */
    std::vector<Theater> getTheatersForMovie(int movieId) const;

    /**
     * @brief Returns available (unbooked) seat IDs for a screening.
     * @param movieId   The movie ID.
     * @param theaterId The theater ID.
     * @return Seat IDs that are still available; empty if screening not found.
     */
    std::vector<std::string> getAvailableSeats(int movieId, int theaterId) const;

    /**
     * @brief Attempts to book the specified seats for a screening.
     *
     * All-or-nothing: if any seat is unavailable or invalid, no seats are booked.
     *
     * @param movieId   The movie ID.
     * @param theaterId The theater ID.
     * @param seatIds   One or more seat IDs to book (e.g. {"a1", "a2"}).
     * @return BookingResult indicating success/failure with a descriptive message.
     */
    BookingResult bookSeats(int movieId, int theaterId,
                           const std::vector<std::string>& seatIds);

private:
    DataStore store_;

    // Per-screening mutex to allow concurrent bookings to different screenings.
    // Key: (movieId, theaterId)
    mutable std::map<std::pair<int, int>, std::mutex> screeningMutexes_;
    mutable std::mutex mapMutex_; // protects access to screeningMutexes_ map

    std::mutex& getMutexForScreening(int movieId, int theaterId) const;
};

#endif // BOOKING_SERVICE_H
