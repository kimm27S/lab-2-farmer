#define _CRT_SECURE_NO_WARNINGS
#include "map.h"
#include <ctype.h>
#include <time.h>

static char** alloc_map(int w, int h) {
    char** m = (char**)malloc(h * sizeof(char*));
    if (!m) return NULL;
    for (int i = 0; i < h; i++) {
        m[i] = (char*)malloc(w * sizeof(char));
        if (!m[i]) {
            for (int j = 0; j < i; j++) free(m[j]);
            free(m);
            return NULL;
        }
    }
    return m;
}

static void free_map(char** m, int h) {
    if (!m) return;
    for (int i = 0; i < h; i++) free(m[i]);
    free(m);
}

static int is_floor_char(char c) {
    return c == FLOOR || c == FLOOR_CRACKED;
}

Direction char_to_direction(int cmd) {
    switch (tolower(cmd)) {
        case 'w': return DIR_UP;
        case 's': return DIR_DOWN;
        case 'a': return DIR_LEFT;
        case 'd': return DIR_RIGHT;
        case 'q': return DIR_QUIT;
        default:  return DIR_NONE;
    }
}

static int find_free_cell(const Map* d, int* ox, int* oy) {
    for (int t = 0; t < MAX_ESCAPE_TRIES; t++) {
        int x = rand() % d->width;
        int y = rand() % d->height;
        if (is_floor_char(d->map[y][x])) { *ox = x; *oy = y; return 1; }
    }
    for (int y = 1; y < d->height - 1; y++)
        for (int x = 1; x < d->width - 1; x++)
            if (is_floor_char(d->map[y][x])) { *ox = x; *oy = y; return 1; }
    return 0;
}

Map* map_generate(int depth, int with_up_stair) {
    Map* d = (Map*)malloc(sizeof(Map));
    if (!d) return NULL;

    d->width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    d->height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    d->depth = depth;

    d->map = alloc_map(d->width, d->height);
    if (!d->map) { free(d); return NULL; }

    for (int y = 0; y < d->height; y++) {
        for (int x = 0; x < d->width; x++) {
            if (x == 0 || y == 0 || x == d->width - 1 || y == d->height - 1)
                d->map[y][x] = WALL;
            else
                d->map[y][x] = (rand() % 2) ? FLOOR : FLOOR_CRACKED;
        }
    }

    int hx, hy;
    if (!find_free_cell(d, &hx, &hy)) { map_destroy(&d); return NULL; }

    if (with_up_stair) {
        int placed = 0;
        int dirs[4][2] = { { 0,-1 },{ 0,1 },{ -1,0 },{ 1,0 } };
        for (int k = 0; k < 4 && !placed; k++) {
            int nx = hx + dirs[k][0];
            int ny = hy + dirs[k][1];
            if (ny > 0 && ny < d->height - 1 && nx > 0 && nx < d->width - 1 &&
                is_floor_char(d->map[ny][nx])) {
                d->map[ny][nx] = STAIR_UP;
                placed = 1;
            }
        }
        if (!placed) {
            int ux, uy;
            if (find_free_cell(d, &ux, &uy)) d->map[uy][ux] = STAIR_UP;
        }
    }

    int dx, dy;
    if (find_free_cell(d, &dx, &dy)) d->map[dy][dx] = STAIR_DOWN;

    entity_init_floor(&d->entities, &d->entity_count, depth, d->width, d->height, d->map);

    FILE* corpse_file = fopen(CORPSE_FILE, "r");
    if (corpse_file) {
        int c_floor, c_gold, c_item_id;
        if (fscanf(corpse_file, "%d %d %d", &c_floor, &c_gold, &c_item_id) == 3) {
            if (c_floor == depth) {
                int cx, cy;
                if (find_free_cell(d, &cx, &cy)) {
                    d->map[cy][cx] = LOOT_SYMBOL;
                    printf("\n[!] Вы чувствуете, что здесь спрятан ваш старый рюкзак...\n");
                }
            }
        }
        fclose(corpse_file);
    }
    
    return d;
}

void map_destroy(Map** pm) {
    if (!pm || !*pm) return;

    if ((*pm)->entities) {
    entity_free(&((*pm)->entities), (*pm)->entity_count);
    }
    
    free_map((*pm)->map, (*pm)->height);
    printf("Память структуры по адресу %p освобождена\n", (void*)*pm);
    free(*pm);
    *pm = NULL;
}

static int is_visible(int hero_x, int hero_y, int px, int py, int radius) {
    int dx = px - hero_x;
    int dy = py - hero_y;
    return (dx * dx + dy * dy) <= (radius * radius);
}

static const char* get_direction_hint(int hero_x, int hero_y, int target_x, int target_y) {
    int dx = target_x - hero_x;
    int dy = target_y - hero_y;
    
    if (dx == 0 && dy == 0) return "вы здесь";

    if (dy < 0 && dx == 0) return "север (W)";
    if (dy > 0 && dx == 0) return "юг (S)";
    if (dx < 0 && dy == 0) return "запад (A)";
    if (dx > 0 && dy == 0) return "восток (D)";
    
    if (dy < 0 && dx < 0) return "северо-запад (W+A)";
    if (dy < 0 && dx > 0) return "северо-восток (W+D)";
    if (dy > 0 && dx < 0) return "юго-запад (S+A)";
    if (dy > 0 && dx > 0) return "юго-восток (S+D)";
    
    return "?";
}

static void draw_map(const Map* d, const Player* p, const Weather* w, int hour) {
    printf("\n===== ЭТАЖ %d =====\n", d->depth);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina,
           p->gold, d->depth, hour);
    weather_print(w);
    
    int current_radius = weather_view_radius(w);
    printf("Радиус обзора: %d\n", current_radius);
    printf("-------------------------------------------------------------\n");

    for (int y = 0; y < d->height; y++) {
        for (int x = 0; x < d->width; x++) {
            if (x == p->x && y == p->y)
                putchar(HERO);
            else if (is_visible(p->x, p->y, x, y, current_radius))
                putchar(d->map[y][x]);
            else
                putchar(UNKNOWN);
        }
        putchar('\n');
    }
    printf("Легенда: '.' пол, ',' трещины, '#' стена, 'T' дерево, 'R' камень, 'M' монстр, 'X' рюкзак\n");
    printf("         'D' спуск, 'U' выход, '@' вы\n");

    int has_stair_up = 0;
    int down_x = -1, down_y = -1;
    int up_x = -1, up_y = -1;

    for (int y = 0; y < d->height; y++) {
        for (int x = 0; x < d->width; x++) {
            if (d->map[y][x] == STAIR_DOWN) { down_x = x; down_y = y; }
            if (d->map[y][x] == STAIR_UP)   { up_x = x;   up_y = y; has_stair_up = 1; }
        }
    }

    printf("\n=== УКАЗАТЕЛИ ===\n");
    if (down_x != -1) {
        printf("⬇ Лестница ВНИЗ (D) находится: %s\n", get_direction_hint(p->x, p->y, down_x, down_y));
    } 
    else {
        printf("⬇ Лестница ВНИЗ (D) на этом этаже не найдена!\n");
    }

    if (has_stair_up) {
        printf("⬆ Лестница ВВЕРХ (U) находится: %s\n", get_direction_hint(p->x, p->y, up_x, up_y));
    }
    else {
        printf("⬆ Лестница ВВЕРХ (U) на этом этаже отсутствует.\n");
    }
    printf("=================================\n");
    printf("[W/A/S/D] шаг, [T] ждать 1 час, [Q] выход (только стоя на U)\n");
}

static int can_step(const Map* d, int nx, int ny) {
    if (nx < 0 || ny < 0 || nx >= d->width || ny >= d->height) return 0;
    if (d->map[ny][nx] == WALL) return 0;
    if (d->map[ny][nx] == TREE || d->map[ny][nx] == ROCK || d->map[ny][nx] == 'M') return 0;
    return 1;
}

static int is_night(int hour) {
    return hour == NIGHT_HOUR;
}

void entity_attack(Player* p, Entity* target, Map* d) {
    int player_dmg = p->attack - (target->attack / 2);
    if (player_dmg < 1) player_dmg = 1;

    target->hp -= player_dmg;

    if (player_dmg > p->stats.max_damage_dealt) {
        p->stats.max_damage_dealt = player_dmg;
    }

    if (target->type == ENT_MONSTER) {
        printf("[!] Вы ударили монстра на %d урона. У него осталось %d HP.\n", player_dmg, target->hp);
    }
    else {
        printf("[!] Вы ударили %c на %d урона. Прочность: %d/%d\n", target->symbol, player_dmg, target->hp, target->max_hp);
    }

    if (target->hp <= 0) {
        target->is_alive = 0;
        d->map[target->y][target->x] = FLOOR;

        if (target->type == ENT_MONSTER) {
            p->gold += 10;
            printf("[+] Монстр повержен! +10 золота.\n");

            p->stats.total_kills++;
        }
        else if (target->type == ENT_TREE || target->type == ENT_ROCK) {
            int placed = 0;
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                if (p->inventory[i] == 0) {
                    p->inventory[i] = target->drop_item_id;
                    placed = 1;
                    break;
                }
            }
            if (!placed) {
                printf("[!] Рюкзак полон!\n");
            }
            else {
                printf("[+] Вы добыли ресурс: %s!\n", g_item_names[target->drop_item_id]);

                p->stats.total_resources++;
            }
        }
        return;
    }

    if (target->attack > 0) {
        int monster_dmg = target->attack - (p->defense / 2);
        if (monster_dmg < 1) monster_dmg = 1;

        if (p->shield_active) {
            printf("[!!!] МАГИЧЕСКИЙ ЩИТ ПОГЛОТИЛ УДАР! Урона нет.\n");
            p->shield_active = 0;
        }
        else {
            p->hp -= monster_dmg;
            printf("[!] Монстр ударил вас на %d урона.\n", monster_dmg);

            if (p->hp > 0 && p->hp < (p->max_hp / 2) && p->shield_used == 0) {
                printf("\n[!!!] ВТОРОЕ ДЫХАНИЕ! Магический щит активирован. Следующий удар будет заблокирован.\n");
                p->shield_active = 1;
                p->shield_used = 1;
            }
        }
    }
}

void adventure_run(Player* p, int* day, int* hour, Weather* w) {
    if (!p) { printf("[!] Персонаж не создан.\n"); return; }
    if (p->hp <= 0) { printf("[!] Вы при смерти! Сначала отдохните (пункт Время -> Лечь спать).\n"); return; }
    if (p->stamina <= 0) { printf("[!] Нет выносливости для похода.\n"); return; }
    if (is_night(*hour)) { printf("[!] Ночью (02:00) фермер должен спать.\n"); return; }

    time_t floor_start = time(NULL);

    p->shield_active = 0;
    p->shield_used = 0;

    weather_randomize(w);
    printf("\n[ Погода на локации ]\n");
    weather_print(w);

    Map* d = map_generate(1, 0);
    if (!d) { printf("[!] Не удалось сгенерировать карту.\n"); return; }

    int hx, hy;
    if (!find_free_cell(d, &hx, &hy)) { map_destroy(&d); return; }
    p->x = hx;
    p->y = hy;

    int running = 1;

    while (running) {
        draw_map(d, p, w, *hour);

        printf("Команда: ");
        int cmd = read_char_choice();
        Direction dir = char_to_direction(cmd);

        if (dir == DIR_QUIT) {
            if (d->map[p->y][p->x] == STAIR_UP) {
                printf("[+] Штатный выход. Этаж: %d, золото сохранено: %d\n", d->depth, p->gold);
                running = 0;
                break;
            } 
            else {
                printf("[!] Здесь нет лестницы наверх (U).\n");
                continue;
            }
        }

        if (tolower(cmd) == 't') {
            int next_hour = *hour + 1;
            int next_day = *day;
            if (next_hour >= 24) { next_hour -= 24; next_day++; }
            if (next_hour == NIGHT_HOUR) {
                printf("[!] Нельзя ждать через 02:00 — нужно спать.\n");
                continue;
            }
            *hour = next_hour;
            *day = next_day;
            continue;
        }

        int dx = 0, dy = 0;
        switch (dir) {
            case DIR_UP:    dy = -1; break;
            case DIR_DOWN:  dy = 1;  break;
            case DIR_LEFT:  dx = -1; break;
            case DIR_RIGHT: dx = 1;  break;
            case DIR_NONE:
            default:
                printf("Неизвестная команда.\n");
                continue;
        }

        if (weather_hurricane_chance(w) > 0 && (rand() % 100) < weather_hurricane_chance(w)) {
            int r = rand() % 4;
            const int dirs[4][2] = { { 0,-1 },{ 0,1 },{ -1,0 },{ 1,0 } };
            int ndx = dirs[r][0], ndy = dirs[r][1];

            int tx = p->x + ndx, ty = p->y + ndy;
            if (tx >= 0 && tx < d->width && ty >= 0 && ty < d->height && d->map[ty][tx] != WALL) {
                dx = ndx;
                dy = ndy;
                printf("[!] Ураган снёс вас на соседнюю клетку!\n");
            }
        }

        int nx = p->x + dx, ny = p->y + dy;

        if (nx < 0 || ny < 0 || nx >= d->width || ny >= d->height || d->map[ny][nx] == WALL) {
            printf("[!] Стена или граница карты.\n");
            continue;
        }

        Entity* target = entity_get_at(d->entities, d->entity_count, nx, ny);
        char dest = d->map[ny][nx];

        if (target == NULL && d->map[ny][nx] == LOOT_SYMBOL) {
            FILE* corpse_file = fopen(CORPSE_FILE, "r");
            if (corpse_file) {
                int c_floor, c_gold, c_item_id;
                if (fscanf(corpse_file, "%d %d %d", &c_floor, &c_gold, &c_item_id) == 3) {
                    p->gold += c_gold;
                    printf("[+] Вы вернули потерянное золото: +%d!\n", c_gold);

                    int placed = 0;
                    for (int i = 0; i < INVENTORY_SIZE; i++) {
                        if (p->inventory[i] == 0) {
                            p->inventory[i] = c_item_id;
                            placed = 1;
                            printf("[+] Вы вернули потерянный предмет: %s!\n", g_item_names[c_item_id]);
                            break;
                        }
                    }
                    if (!placed) printf("[!] Инвентарь полон, предмет остался лежать!\n");
                }
                fclose(corpse_file);
            }
            remove(CORPSE_FILE);
            d->map[ny][nx] = FLOOR;
            p->x = nx; p->y = ny;
        
            p->stamina -= 2;
            if (p->stamina < 0) p->stamina = 0;
        
            continue;
        }

        if (target != NULL) {
            p->stamina -= 2;
            if (p->stamina < 0) p->stamina = 0;
        
                if (target->type == ENT_HEAL) {
                    p->hp += 20;
                    if (p->hp > p->max_hp) p->hp = p->max_hp;
                    p->stamina += 10;
                    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
            
                    target->is_alive = 0;
                    d->map[ny][nx] = FLOOR;
                    p->x = nx;
                    p->y = ny;
                    printf("[+] Вы подобрали аптечку! HP и Стамина восстановлены.\n");
                }
                else {
                    entity_attack(p, target, d);
                }
        }
        else {
            p->x = nx;
            p->y = ny;
            p->stats.total_steps++;
        
            int cost = STEP_STAMINA_COST * weather_stamina_multiplier(w);
            p->stamina -= cost;
            if (p->stamina < 0) p->stamina = 0;
        }

        if (target == NULL && dest == STAIR_DOWN) {
            int new_depth = d->depth + 1;
            int reward = BASE_GOLD_MULTIPLIER * new_depth;
            p->gold += reward;
            printf("[+] Спуск! Этаж %d. Награда: +%d золота.\n", new_depth, reward);
        
            p->stamina -= FLOOR_STAMINA_COST;
            if (p->stamina < 0) p->stamina = 0;
        
            (*hour)++;
            if (*hour >= 24) { *hour -= 24; (*day)++; }
        
            weather_randomize(w);
            p->shield_used = 0;
            p->shield_active = 0;

            time_t floor_end = time(NULL);
            double floor_time = difftime(floor_end, floor_start);

            if (floor_time > 0 && floor_time < p->stats.best_floor_time) {
                p->stats.best_floor_time = floor_time;
            }
            p->stats.total_play_time += floor_time;
            
            if (d->depth > p->stats.max_depth) p->stats.max_depth = d->depth;
            
            floor_start = time(NULL);
        
            Map* newd = map_generate(new_depth, 1);
            if (!newd) { printf("[!] Не удалось сгенерировать этаж.\n"); running = 0; break; }
            map_destroy(&d);
            d = newd;
        
            if (!find_free_cell(d, &hx, &hy)) { running = 0; break; }
            p->x = hx;
            p->y = hy;

            if (p->stamina <= 0 || p->hp <= 0 || is_night(*hour)) {
                printf("\n[!] ОБМОРОК!\n");
                int loss = p->gold / 2;
                p->gold -= loss;
                
                int lost_item = 0;
                for (int i = INVENTORY_SIZE - 1; i >= 0; i--) {
                    if (p->inventory[i] != 0) { lost_item = p->inventory[i]; p->inventory[i] = 0; break; }
                }
                FILE* cf = fopen(CORPSE_FILE, "w");
                if (cf) {
                    fprintf(cf, "%d %d %d", d->depth, loss, lost_item);
                    fclose(cf);
                    printf("[!] Вы потеряли %d золота и предмет. Рюкзак остался на этаже %d.\n", loss, d->depth);
                }
                running = 0;
            }

            continue;
        }

        if (target == NULL && dest == STAIR_UP) {
            printf("[!] Вы на лестнице наверх. Нажмите Q.\n");
        }

        if (p->stamina <= 0 || p->hp <= 0 || is_night(*hour)) {
            printf("\n[!] ОБМОРОК!\n");
        
            int loss = p->gold / 2;
            p->gold -= loss;
        
            printf("[!] Вы потеряли %d золота.\n", loss);
        
            int lost_item = 0;
            for (int i = INVENTORY_SIZE - 1; i >= 0; i--) {
                if (p->inventory[i] != 0) {
                    lost_item = p->inventory[i];
                    p->inventory[i] = 0;
                    break;
                }
            }
        
            FILE* corpse_file = fopen(CORPSE_FILE, "w");
            if (corpse_file) {
                fprintf(corpse_file, "%d %d %d", d->depth, loss, lost_item);
                fclose(corpse_file);
                printf("[!] Рюкзак остался на этаже %d.\n", d->depth);
            }
        
            printf("[!] Спасатели забрали %d золота. Возврат домой.\n", loss);
            running = 0;
        }
    }

    map_destroy(&d);
}
