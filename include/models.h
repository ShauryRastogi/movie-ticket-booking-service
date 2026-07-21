#ifndef MODELS_H
#define MODELS_H

/**
 * @file models.h
 * @brief Core data structures for the ticket booking system.
 */

#include <string>
#include <map>
#include <vector>

/**
 * @brief Represents a movie currently playing.
 */
struct Movie {
    int id;              ///< Unique movie identifier.
    std::string title;   ///< Display title of the movie.
};

/**
 * @brief Represents a physical theater/cinema hall.
 */
struct Theater {
    int id;              ///< Unique theater identifier.
    std::string name;    ///< Display name of the theater.
};

/**
 * @brief Represents a specific showing of a movie at a theater.
 *
 * Each screening maintains its own independent set of 20 seats.
 */
struct Screening {
    int movieId;         ///< ID of the movie being shown.
    int theaterId;       ///< ID of the theater hosting this screening.
    /// Seat ID to booked status. Key: seat label (e.g. "a1"), Value: true if booked.
    std::map<std::string, bool> seats;
};

/**
 * @brief Result of a booking attempt.
 */
struct BookingResult {
    bool success;            ///< Whether the booking succeeded.
    std::string message;     ///< Human-readable status or error message.
};

#endif // MODELS_H
