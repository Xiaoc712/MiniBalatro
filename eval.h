#ifndef EVAL_H
#define EVAL_H

#include "cards.h"

PokerHandType eval_hand_type(void);
int eval_hand(const int cards[], int cnt);

#endif
