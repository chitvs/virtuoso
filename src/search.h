/*
 * search.h
 *
 * Alpha-beta search
 */

#pragma once

#include "move.h"

#include <atomic>
#include <cstdint>

#define MAX_PLY 64

// scores above MATE - MAX_PLY mean "mate found", the distance is MATE - score
#define INF  50000
#define MATE 49000

/*
 * Search limits
 *
 * depth:   maximum depth, MAX_PLY - 1 if there is no limit
 * time_ms: time available for this move, -1 if there is no limit
 */
struct SearchLimits {
	int     depth   = MAX_PLY - 1;
	int64_t time_ms = -1;
};

/*
 * Set to true to stop the search as soon as possible: the UCI thread
 * does it on "stop", the search itself when the time is up.
 */
extern std::atomic<bool> stop_search;

/*
 * Search the current position with iterative deepening, printing one
 * info line per iteration and "bestmove" at the end. Returns the best move.
 */
Move search_position(const SearchLimits &limits);
