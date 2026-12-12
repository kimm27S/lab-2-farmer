#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void save_game(Player* p, int day, int hour, const char* filename) {
    if (!p) return;
    FILE* f = fopen(filename, "w");
    if (!f) { printf("[!] Не удалось сохранить игру!\n"); return; }

    p->last_save_time = time(NULL);

    fprintf(f, "NAME %s\n", p->name);

    fprintf(f, "STATS %d %d %d %d %d %d %d %d %lf %lf %d %d\n",
        p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, p->attack, p->defense, p->shield_used,
        p->stats.best_floor_time, p->stats.total_play_time, day, hour);

    fprintf(f, "TIME %lld\n", (long long)p->last_save_time);

    fprintf(f, "INV");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, " %d", p->inventory[i]);
    }
    fprintf(f, "\n");

    fprintf(f, "STATS_VALS %d %d %d %d %d %d %d\n",
        p->stats.total_steps, p->stats.total_resources, p->stats.total_heals,
        p->stats.total_kills, p->stats.max_depth,
        p->stats.max_damage_dealt, p->stats.max_damage_taken);

    fclose(f);
    printf("[+] Игра успешно сохранена в %s\n", filename);
}

Player* load_game(int* day, int* hour, const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) { printf("[!] Файл сохранения не найден!\n"); return NULL; }

    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) { fclose(f); return NULL; }
    memset(p, 0, sizeof(Player));

    char line[256];

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "NAME %32s", p->name);
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "STATS %d %d %d %d %d %d %d %d %lf %lf %d %d",
            &p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold, &p->attack, &p->defense, &p->shield_used,
            &p->stats.best_floor_time, &p->stats.total_play_time, day, hour);
    }

    if (fgets(line, sizeof(line), f)) {
        long long save_time;
        sscanf(line, "TIME %lld", &save_time);
        p->last_save_time = (time_t)save_time;
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "INV %d %d %d %d %d %d %d %d %d %d",
            &p->inventory[0], &p->inventory[1], &p->inventory[2], &p->inventory[3], &p->inventory[4],
            &p->inventory[5], &p->inventory[6], &p->inventory[7], &p->inventory[8], &p->inventory[9]);
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "STATS_VALS %d %d %d %d %d %d %d",
            &p->stats.total_steps, &p->stats.total_resources, &p->stats.total_heals,
            &p->stats.total_kills, &p->stats.max_depth, &p->stats.max_damage_dealt, &p->stats.max_damage_taken);
    }

    p->x = p->y = 0;
    p->shield_active = 0;

    fclose(f);
    printf("[+] Профиль '%s' успешно загружен!\n", p->name);
    return p;
}
