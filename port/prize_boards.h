/* The boards that are won (prize_boards.c) */
#pragma once
#include <stdint.h>
#include "board_file.h"
enum { NEON_BOARDS = 3, /* one of each style; then one for each of the ten courses */ PRIZE_BOARDS = NEON_BOARDS + 10 };
int prize_board(int n, Board *b);                  /* draw it; 1 = there is such a board */
int prize_board_glows(const uint16_t *colours);    /* 1 = these are the colours of a neon board */
