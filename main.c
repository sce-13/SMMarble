#include "smm_common.h"
#include "smm_database.h"
#include "smm_object.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestConfig.txt"

typedef struct {
    char name[MAX_CHARNAME];
    long long credit;
    long long energy;
    int position;
    int experiment_target;
} smm_player_t;

static int readLine(FILE* stream, char* line, int size)
{
    if (fgets(line, size, stream) == NULL)
        return ferror(stream) ? -1 : 0;
    if (strchr(line, '\n') != NULL || feof(stream))
        return 1;

    int ch;
    while ((ch = fgetc(stream)) != '\n' && ch != EOF) {
    }
    return -1;
}

static int parseInt(const char* text, int* value)
{
    char* end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX)
        return 0;
    *value = (int)number;
    return 1;
}

static int addObject(int list, void* obj)
{
    if (obj == NULL)
        return 0;
    if (smmdb_addTail(list, obj) == 0)
        return 1;
    free(obj);
    return 0;
}

static int loadConfig(const char* path, int list, int* laboratory)
{
    static const char separators[] = " \t\r\n\v\f";
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "Cannot open %s.\n", path);
        return 0;
    }

    char line[512];
    int status;
    int line_number = 0;
    while ((status = readLine(file, line, sizeof line)) == 1) {
        ++line_number;
        char* row = line;
        if (line_number == 1 && strncmp(row, "\xEF\xBB\xBF", 3) == 0)
            row += 3;
        char* name = strtok(row, separators);
        if (name == NULL) {
            if (list == LISTNO_NODE)
                break;
            continue;
        }

        int type = 0;
        int credit = 0;
        int energy = 0;
        int index = smmdb_len(list);
        if (strlen(name) >= MAX_CHARNAME)
            break;
        if (list == LISTNO_NODE) {
            const char* type_text = strtok(NULL, separators);
            const char* credit_text = strtok(NULL, separators);
            const char* energy_text = strtok(NULL, separators);
            if (energy_text == NULL || !parseInt(type_text, &type) ||
                !parseInt(credit_text, &credit) || !parseInt(energy_text, &energy) ||
                type < SMMNODE_TYPE_LECTURE || type > SMMNODE_TYPE_FESTIVAL ||
                (index == 0 && type != SMMNODE_TYPE_HOME))
                break;
        } else if (list == LISTNO_FOODCARD) {
            const char* energy_text = strtok(NULL, separators);
            if (energy_text == NULL || !parseInt(energy_text, &energy))
                break;
        }
        if (strtok(NULL, separators) != NULL)
            break;
        if (!addObject(list, smmObj_genNodeGradeObj(name, type, credit, energy, 0))) {
            fprintf(stderr, "Cannot store %s line %d.\n", path, line_number);
            fclose(file);
            return 0;
        }
        if (list == LISTNO_NODE && type == SMMNODE_TYPE_LABORATORY && *laboratory < 0)
            *laboratory = index;
    }
    fclose(file);
    if (status != 0 || (list == LISTNO_NODE && smmdb_len(list) == 0)) {
        fprintf(stderr, "Invalid configuration in %s near line %d.\n",
                path, line_number + (status == -1 || line_number == 0));
        return 0;
    }
    return 1;
}

static int checkBoard(int laboratory)
{
    for (int i = 0; i < smmdb_len(LISTNO_NODE); ++i) {
        const void* node = smmdb_getData(LISTNO_NODE, i);
        int type = smmObj_getNodeGradeType(node);
        if ((type == SMMNODE_TYPE_GOTOLAB && laboratory < 0) ||
            (type == SMMNODE_TYPE_FOODCHANCE && smmdb_len(LISTNO_FOODCARD) == 0) ||
            (type == SMMNODE_TYPE_FESTIVAL && smmdb_len(LISTNO_FESTCARD) == 0)) {
            fprintf(stderr, "Missing laboratory or card data for %s.\n",
                    smmObj_getNodeGradeName(node));
            return 0;
        }
    }
    return 1;
}

static int readPlayerCount(void)
{
    char line[256];
    int count;
    for (;;) {
        printf("Number of players (1-%d): ", MAX_PLAYER);
        int status = readLine(stdin, line, sizeof line);
        if (status == 0 || ferror(stdin))
            return 0;
        if (status == 1) {
            line[strcspn(line, "\r\n")] = '\0';
            if (parseInt(line, &count) && count >= 1 && count <= MAX_PLAYER)
                break;
        }
        puts("Enter a valid player count.");
    }
    return count;
}

static int generatePlayers(smm_player_t players[], int count, int initEnergy)
{
    char line[256];
    for (int i = 0; i < count; ++i) {
        for (;;) {
            printf("Player %d name: ", i + 1);
            int status = readLine(stdin, line, sizeof line);
            if (status == 0 || ferror(stdin))
                return 0;
            char* name = line;
            while (isspace((unsigned char)*name))
                ++name;
            size_t length = strlen(name);
            while (length > 0 && isspace((unsigned char)name[length - 1]))
                name[--length] = '\0';
            if (status == 1 && length > 0 && length < MAX_CHARNAME) {
                strcpy(players[i].name, name);
                players[i].energy = initEnergy;
                break;
            }
            puts("Enter a nonempty name shorter than 200 bytes.");
        }
    }
    return 1;
}

static void printPlayerStatus(const smm_player_t players[], int count)
{
    for (int i = 0; i < count; ++i) {
        const smm_player_t* player = &players[i];
        const void* node = smmdb_getData(LISTNO_NODE, player->position);
        printf("%s | position: %s | experiment: %s | credit: %lld | energy: %lld\n",
               player->name, smmObj_getNodeGradeName(node),
               player->experiment_target ? "in progress" : "none",
               player->credit, player->energy);
    }
}

static int rollDie(void)
{
    char line[256];
    printf("Press Enter to roll: ");
    if (readLine(stdin, line, sizeof line) == 0 || ferror(stdin))
        return 0;
    int die = rand() % MAX_DIE + 1;
    printf("Rolled %d.\n", die);
    return die;
}

static int goForward(smm_player_t* player, int step, int board_size)
{
    const void* start = smmdb_getData(LISTNO_NODE, player->position);
    printf("Path: %s", smmObj_getNodeGradeName(start));
    for (int i = 0; i < step; ++i) {
        player->position = (player->position + 1) % board_size;
        const void* node = smmdb_getData(LISTNO_NODE, player->position);
        printf(" -> %s", smmObj_getNodeGradeName(node));
        if (smmObj_getNodeGradeType(node) == SMMNODE_TYPE_HOME) {
            player->energy += smmObj_getNodeGradeEnergy(node);
            if (player->credit >= GRADUATE_CREDIT) {
                putchar('\n');
                return 1;
            }
        }
    }
    putchar('\n');
    return 0;
}

static int takeLecture(smm_player_t* player, int history, const void* node)
{
    const char* name = smmObj_getNodeGradeName(node);
    int energy = smmObj_getNodeGradeEnergy(node);
    int credit = smmObj_getNodeGradeCredit(node);

    for (int i = 0; i < smmdb_len(history); ++i) {
        const void* record = smmdb_getData(history, i);
        if (strcmp(name, smmObj_getNodeGradeName(record)) == 0) {
            printf("%s has already taken %s.\n", player->name, name);
            return 1;
        }
    }
    if (player->energy < energy) {
        printf("%s requires %d energy.\n", name, energy);
        return 1;
    }

    char line[256];
    for (;;) {
        printf("Take %s for %d credits and %d energy? (y/n): ", name, credit, energy);
        int status = readLine(stdin, line, sizeof line);
        if (status == 0 || ferror(stdin))
            return 0;
        if (status != 1)
            continue;
        line[strcspn(line, "\r\n")] = '\0';
        if (strcmp(line, "n") == 0 || strcmp(line, "N") == 0)
            return 1;
        if (strcmp(line, "y") == 0 || strcmp(line, "Y") == 0)
            break;
    }

    void* record = smmObj_genNodeGradeObj(name, SMMNODE_TYPE_LECTURE,
                                           credit, energy, rand() % SMM_GRADE_COUNT);
    if (!addObject(history, record)) {
        fprintf(stderr, "Cannot store the lecture record.\n");
        return -1;
    }
    player->credit += credit;
    player->energy -= energy;
    printf("%s earned %s in %s.\n", player->name, smmObj_getGradeName(record), name);
    return 1;
}

static void attemptExperiment(smm_player_t* player, int die)
{
    const void* lab = smmdb_getData(LISTNO_NODE, player->position);
    int energy = smmObj_getNodeGradeEnergy(lab);
    player->energy -= energy;
    if (die >= player->experiment_target) {
        player->experiment_target = 0;
        printf("Experiment complete. Energy spent: %d.\n", energy);
    } else {
        printf("Experiment continues. Target: %d. Energy spent: %d.\n",
               player->experiment_target, energy);
    }
}

static int actionNode(smm_player_t* player, int history, int laboratory)
{
    const void* node = smmdb_getData(LISTNO_NODE, player->position);
    switch (smmObj_getNodeGradeType(node)) {
        case SMMNODE_TYPE_LECTURE:
            return takeLecture(player, history, node);
        case SMMNODE_TYPE_RESTAURANT: {
            int energy = smmObj_getNodeGradeEnergy(node);
            player->energy += energy;
            printf("%s | energy: %+d\n", smmObj_getNodeGradeName(node), energy);
            break;
        }
        case SMMNODE_TYPE_GOTOLAB: {
            player->position = laboratory;
            player->experiment_target = rand() % MAX_DIE + 1;
            const void* lab = smmdb_getData(LISTNO_NODE, laboratory);
            printf("Moved to %s. Experiment target: %d.\n",
                   smmObj_getNodeGradeName(lab), player->experiment_target);
            break;
        }
        case SMMNODE_TYPE_FOODCHANCE: {
            const void* card = smmdb_getData(LISTNO_FOODCARD, rand() % smmdb_len(LISTNO_FOODCARD));
            int energy = smmObj_getNodeGradeEnergy(card);
            player->energy += energy;
            printf("Food card: %s | energy: %+d\n", smmObj_getNodeGradeName(card), energy);
            break;
        }
        case SMMNODE_TYPE_FESTIVAL: {
            const void* card = smmdb_getData(LISTNO_FESTCARD, rand() % smmdb_len(LISTNO_FESTCARD));
            char line[256];
            printf("Festival mission: %s\n", smmObj_getNodeGradeName(card));
            printf("Press Enter after completing the mission: ");
            return readLine(stdin, line, sizeof line) != 0 && !ferror(stdin);
        }
        default:
            break;
    }
    return 1;
}

static void printGrades(const smm_player_t* player, int history)
{
    printf("\n%s graduated with %lld credits.\n", player->name, player->credit);
    puts("Lecture | Credits | Grade");
    for (int i = 0; i < smmdb_len(history); ++i) {
        const void* record = smmdb_getData(history, i);
        printf("%s | %d | %s\n", smmObj_getNodeGradeName(record),
               smmObj_getNodeGradeCredit(record), smmObj_getGradeName(record));
    }
}

static int runGame(void)
{
    int laboratory = -1;
    if (!loadConfig(BOARDFILEPATH, LISTNO_NODE, &laboratory) ||
        !loadConfig(FOODFILEPATH, LISTNO_FOODCARD, &laboratory) ||
        !loadConfig(FESTFILEPATH, LISTNO_FESTCARD, &laboratory) ||
        !checkBoard(laboratory))
        return EXIT_FAILURE;

    int board_size = smmdb_len(LISTNO_NODE);
    printf("Board: %d spaces\n", board_size);
    srand((unsigned)time(NULL));
    int count = readPlayerCount();
    if (count == 0)
        return ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;

    smm_player_t* players = calloc((size_t)count, sizeof *players);
    if (players == NULL) {
        fprintf(stderr, "Cannot allocate memory for %d players.\n", count);
        return EXIT_FAILURE;
    }

    int initEnergy = smmObj_getNodeGradeEnergy(smmdb_getData(LISTNO_NODE, 0));
    if (!generatePlayers(players, count, initEnergy)) {
        free(players);
        return ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;
    }

    int exit_status = EXIT_SUCCESS;
    for (int turn = 0; ; turn = (turn + 1) % count) {
        smm_player_t* player = &players[turn];
        int history = LISTNO_OFFSET_GRADE + turn;
        puts("");
        printPlayerStatus(players, count);
        printf("%s's turn.\n", player->name);
        int die = rollDie();
        if (die == 0)
            break;

        if (player->experiment_target != 0) {
            attemptExperiment(player, die);
            if (player->experiment_target != 0)
                continue;
        }
        if (goForward(player, die, board_size)) {
            printGrades(player, history);
            break;
        }
        int result = actionNode(player, history, laboratory);
        if (result <= 0) {
            if (result < 0)
                exit_status = EXIT_FAILURE;
            break;
        }
    }
    if (ferror(stdin))
        exit_status = EXIT_FAILURE;
    free(players);
    return exit_status;
}

int main(void)
{
    int result = runGame();
    for (int list = LISTNO_NODE; list < LISTNO_OFFSET_GRADE + MAX_PLAYER; ++list) {
        for (int index = smmdb_len(list) - 1; index >= 0; --index)
            smmdb_deleteData(list, index);
    }
    return result;
}
