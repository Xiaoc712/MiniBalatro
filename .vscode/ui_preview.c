#include "../game.h"

// UI preview only. Build with this file or game.c, never both.
GameState state = GS_INTRO;
int money = 4, cards_left = 52, round_no = 1, bonus = 3, target = 300;
int score = 0, score_gain = 0, chip = 0, mul = 0;
int discards_times = 3, plays_times = 4;
