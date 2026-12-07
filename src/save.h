#ifndef SAVE_H
#define SAVE_H
#include "player.h"

void save_game(Player* p, int day, int hour, const char* filename);
Player* load_game(int* day, int* hour, const char* filename);

#endif
