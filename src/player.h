#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

typedef enum {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER,
    MENU_CARD,
    MENU_TIME_MENU,
    MENU_INVENTORY,
    MENU_ADD_ITEM,
    MENU_DROP_ITEM,
    MENU_UNIQUE_ITEMS,
    MENU_FIND_ITEM,
    MENU_DIARY,
    MENU_ENCYCLOPEDIA,
    MENU_ADVENTURE
    MENU_SAVE,
    MENU_LOAD,
    MENU_STATS
} MenuAction;

typedef struct {
    int total_steps;
    int total_resources;
    int total_heals;
    int total_kills;
    int max_depth;
    int max_damage_dealt;
    int max_damage_taken;
    double best_floor_time;
    double total_play_time;
} Stats;

typedef struct Player {
    char name[FARMER_NAME_LEN];
    int  hp, max_hp;
    int  stamina, max_stamina;
    int  gold;
    int  attack, defense;
    int  shield_active, shield_used;
    int  x, y;
    int  inventory[INVENTORY_SIZE];

    Stats stats;
    time_t last_save_time;
} Player;

extern char g_item_names[MAX_ITEMS][MAX_NAME_LEN];
void load_items(void);

Player* player_create(void);
void    player_destroy(Player** p);
void    player_print_card(const Player* p, int day, int hour);
void    player_print_inventory(const Player* p);
void    player_print_stats(const Player* p);

void player_add_item(Player* p);
void player_drop_item(Player* p);
void player_print_unique(const Player* p);
void player_find_item(const Player* p);
void player_write_diary(const Player* p, int day, int hour);
void player_rest(Player* p);

#endif
