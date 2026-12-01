/*
 * uci.h
 *
 * UCI protocol: the engine reads commands from stdin and answers on
 * stdout, so any UCI GUI (Cute Chess, Arena, En Croissant...) or testing
 * tool (fastchess, cutechess-cli) can play with it.
 *
 * reference: https://backscattering.de/chess/uci/
 *            https://chessprogramming.org/UCI
 */

#pragma once

// read and execute UCI commands until "quit" or end of input
void uci_loop();
