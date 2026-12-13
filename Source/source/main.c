
#include <nds.h>
#include <stdio.h>
#include <stdbool.h>
#include <strings.h>
#include <fat.h>
#include <sys/stat.h>
#include "logo.h"
#include <dirent.h>
#include <string.h>
#define LOGO_WIDTH 180
#define LOGO_HEIGHT 180
#define INK_SCREEN_WIDTH 256
#define MAX_GAMES 100

typedef struct
{
    char name[128];
    char path[256];
} Game;

Game games[MAX_GAMES];
int gameCount = 0;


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

        snprintf(games[gameCount].name,
                 sizeof(games[gameCount].name),
                 "%s", entry->d_name);

        snprintf(games[gameCount].path,
                 sizeof(games[gameCount].path),
                 "%s", fullPath);

        gameCount++;
    }

    closedir(dir);
}

// LISTA GIOCHI
int selected = 0;
int firstVisible = 0;

while (1)
{
    consoleClear();

    iprintf("\n INKOS R4");
    iprintf("\n Giochi trovati: %d\n\n", gameCount);

    if (gameCount == 0)
    {
        iprintf(" Nessun gioco trovato.");
    }
    else
    {
        for (int i = 0; i < 10; i++)
        {
            int index = firstVisible + i;

            if (index >= gameCount)
                break;

            iprintf("%c %.27s\n",
                index == selected ? '>' : ' ',
                games[index].name);
        }
    }

    scanKeys();
    int keys = keysDown();

    if (gameCount > 0)
    {
        if ((keys & KEY_UP) && selected > 0)
            selected--;

        if ((keys & KEY_DOWN) && selected < gameCount - 1)
            selected++;

        if (selected < firstVisible)
            firstVisible = selected;

        if (selected >= firstVisible + 10)
            firstVisible = selected - 9;
    }

    swiWaitForVBlank();
}
