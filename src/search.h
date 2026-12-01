/*
 * search.h
 *
 * Alpha-beta search
 */

#pragma once

#include "move.h"

#include <cstdint>

#define MAX_PLY 64

// scores above MATE - MAX_PLY mean "mate found", the distance is MATE - score
#define INF  50000
#define MATE 49000

/*
 * Search the current position with iterative deepening up to depth,
 * printing one info line per iteration. Returns the best move.
 */
Move search_position(int depth);
