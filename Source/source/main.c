
#include <nds.h>
#include <stdio.h>
#include <stdbool.h>
#include <strings.h>
#include <string.h>
#include <fat.h>
#include <sys/stat.h>
#include <dirent.h>

#include "logo.h"
#include "background.h"
#include "title.h"

#define LOGO_WIDTH 180
#define LOGO_HEIGHT 180
#define TITLE_WIDTH 256
#define TITLE_HEIGHT 80
#define MAX_GAMES 100
#define MENU_VISIBLE 8

#define PLAY_X 48
#define PLAY_Y 105
#define PLAY_W 160
#define PLAY_H 50
#define PLAY_R 12

typedef struct
{
    char name[128];
    char path[256];
} Game;

Game games[MAX_GAMES];

int gameCount = 0;
int selectedGame = 0;
int firstVisible = 0;

bool detailsScreen = false;
bool playMessageScreen = false;

PrintConsole topConsole;
PrintConsole bottomConsole;

u16 *topScreen;
u16 *bottomScreen;

// ROM FORMAT DETECTION
bool isRomFile(const char *name)
{
    const char *ext = strrchr(name, '.');

    if (ext == NULL)
        return false;

    return
        strcasecmp(ext, ".nds") == 0 ||
        strcasecmp(ext, ".gba") == 0 ||
        strcasecmp(ext, ".gb") == 0 ||
        strcasecmp(ext, ".gbc") == 0 ||
        strcasecmp(ext, ".nes") == 0 ||
        strcasecmp(ext, ".sfc") == 0 ||
        strcasecmp(ext, ".smc") == 0;
}

// GAME SCANNER
void scanFolder(const char *folder)
{
    DIR *dir = opendir(folder);

    if (dir == NULL)
        return;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.')
            continue;

        char fullPath[256];

        snprintf(fullPath, sizeof(fullPath),
                 "%s/%s", folder, entry->d_name);

        struct stat st;

        if (stat(fullPath, &st) != 0 || !S_ISREG(st.st_mode))
            continue;

        if (!isRomFile(entry->d_name))
            continue;

        if (gameCount >= MAX_GAMES)
            break;
