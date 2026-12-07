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
    for (int i = 0; i < INVENTORY_SIZE; i++) fprintf(f, " %d", p->inventory[i]);
    fprintf(f, "\n");

    fprintf(f, "STATS_VALS %d %d %d %d %d %d %d\n",
        p->stats.total_steps, p->stats.total_resources, p->stats.total_heals,
        p->stats.total_kills, p->stats.max_depth, p->stats.max_damage_dealt, p->stats.max_damage_taken);

    fclose(f);
    printf("[+] Игра успешно сохранена в %s\n", filename);
}

Player* load_game(int* day, int* hour, const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) { printf("[!] Файл сохранения не найден!\n"); return NULL; }

    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) { fclose(f); return NULL; }

    char name[FARMER_NAME_LEN];
    long long save_time;
    int int_day, int_hour;

    if (fscanf(f, "NAME %32s\n", name) != 1) { free(p); fclose(f); return NULL; }
    strcpy(p->name, name);

    if (fscanf(f, "STATS %d %d %d %d %d %d %d %d %lf %lf %d %d\n",
        &p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold, &p->attack, &p->defense, &p->shield_used,
        &p->stats.best_floor_time, &p->stats.total_play_time, &int_day, &int_hour) != 12) {
        free(p); fclose(f); return NULL;
    }
    *day = int_day; *hour = int_hour;

    if (fscanf(f, "TIME %lld\n", &save_time) == 1) p->last_save_time = (time_t)save_time;

    if (fscanf(f, "INV") != 0) {
        for (int i = 0; i < INVENTORY_SIZE; i++) fscanf(f, "%d", &p->inventory[i]);
    }

    if (fscanf(f, "STATS_VALS %d %d %d %d %d %d %d\n",
        &p->stats.total_steps, &p->stats.total_resources, &p->stats.total_heals,
        &p->stats.total_kills, &p->stats.max_depth, &p->stats.max_damage_dealt, &p->stats.max_damage_taken) != 7) {
    }

    p->x = p->y = 0;
    p->shield_active = 0;

    fclose(f);
    printf("[+] Профиль '%s' успешно загружен!\n", p->name);
    return p;
}
