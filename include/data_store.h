#ifndef DATA_STORE_H
#define DATA_STORE_H

/**
 * @file data_store.h
 * @brief In-memory data store for movies, theaters, and screenings.
 */

#include "models.h"
#include <vector>
#include <string>

/**
 * @brief In-memory data store that holds all movies, theaters, and screenings.
 *
 * Initializes with sample data on construction. This class is NOT thread-safe
 * on its own; the service layer (BookingService) handles synchronization.
 */
class DataStore {
public:
    DataStore();

    /** @brief Returns all movies in the system. */
    const std::vector<Movie>& getMovies() const;

    /** @brief Returns all theaters in the system. */
    const std::vector<Theater>& getTheaters() const;

    /**
     * @brief Returns theaters showing a particular movie.
     * @param movieId The movie to look up.
     * @return List of theaters; empty if movieId is invalid.
     */
    std::vector<Theater> getTheatersForMovie(int movieId) const;

    /**
     * @brief Finds a screening for a given movie/theater combination.
     * @param movieId  The movie ID.
     * @param theaterId The theater ID.
     * @return Pointer to the screening, or nullptr if not found.
     */
    Screening* getScreening(int movieId, int theaterId);

    /** @copydoc getScreening(int, int) */
    const Screening* getScreening(int movieId, int theaterId) const;

private:
    std::vector<Movie> movies_;
    std::vector<Theater> theaters_;
    std::vector<Screening> screenings_;

    /** @brief Creates the default 20-seat layout (rows a-e, columns 1-4). */
    static std::map<std::string, bool> createSeatMap();
};

#endif // DATA_STORE_H
