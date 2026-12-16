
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
#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192
#define MAX_GAMES 100
#define MENU_VISIBLE 8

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

// FOLDER CHECK
bool checkFolder(const char *path)
{
    struct stat st;

    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return true;

    consoleClear();

    iprintf("\n\n MISSING FOLDER!\n\n");
    iprintf(" %s\n\n", path);
    iprintf(" A = CREATE\n");
    iprintf(" B = SKIP\n");

    while (1)
    {
        scanKeys();
        int keys = keysDown();

        if (keys & KEY_A)
        {
            if (mkdir(path, 0777) == 0)
                return true;

            iprintf("\n Creation failed!");
            return false;
        }

        if (keys & KEY_B)
            return false;

        swiWaitForVBlank();
    }
}

// BACKGROUND IMAGE
void drawBackground(u16 *screen)
{
    const u16 *image = (const u16 *)backgroundBitmap;

    for (int y = 0; y < SCREEN_HEIGHT; y++)
    {
        for (int x = 0; x < SCREEN_WIDTH; x++)
        {
            screen[y * SCREEN_WIDTH + x] =
                image[y * SCREEN_WIDTH + x] | 0x8000;
        }
    }
}

// GAME MENU
void drawGameMenu(void)
{
    consoleClear();

    iprintf("        INK N' JOY R4\n");
    iprintf("------------------------------\n");
    iprintf("Games Found: %d\n\n", gameCount);

    if (gameCount == 0)
    {
        iprintf("No Games Found!\n\n");
        iprintf("Add games to the\n");
        iprintf("ROMs folders.");
    }
    else
    {
        for (int i = 0; i < MENU_VISIBLE; i++)
        {
            int index = firstVisible + i;

            if (index >= gameCount)
                break;

            iprintf("%c %s\n",
                index == selectedGame ? '>' : ' ',
                games[index].name);
        }

        iprintf("\n------------------------------\n");
        iprintf("UP/DOWN: SELECT\n");
        iprintf("A: GAME DETAILS");
    }
}

// GAME DETAILS
void drawGameDetails(void)
{
    consoleClear();

    iprintf("\n\n");
    iprintf("       GAME DETAILS\n\n");

    iprintf(" %s\n\n", games[selectedGame].name);

    iprintf("       [ GAME ICON ]\n\n");
    iprintf("          [ PLAY ]\n\n");

    iprintf(" PRESS START OR TOUCH PLAY\n\n");
    iprintf(" B: BACK TO GAME LIST");
}

// PLAY SCREEN
void drawPlayMessage(void)
{
    consoleClear();

    iprintf("\n\n\n");
    iprintf("     GAME LAUNCHER\n\n");
    iprintf(" Selected game:\n\n");
    iprintf(" %s\n\n", games[selectedGame].name);
    iprintf(" Game loading is\n");
    iprintf(" not implemented yet.\n\n");
    iprintf(" Press B to go back.");
}

// MAIN PROGRAM
int main(void)
{
    // TOP SCREEN: LOGO
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int topBg = bgInit(3, BgType_Bmp16,
                       BgSize_B16_256x256, 0, 0);

    bgShow(topBg);

    setBackdropColor(0x7FFF);

    u16 *topScreen = (u16 *)bgGetGfxPtr(topBg);

    const u16 *logo = (const u16 *)logoBitmap;

    int logoX = (SCREEN_WIDTH - LOGO_WIDTH) / 2;
    int logoY = (SCREEN_HEIGHT - LOGO_HEIGHT) / 2;

    for (int y = 0; y < SCREEN_HEIGHT; y++)
    {
        for (int x = 0; x < SCREEN_WIDTH; x++)
            topScreen[y * SCREEN_WIDTH + x] = 0xFFFF;
    }

    for (int y = 0; y < LOGO_HEIGHT; y++)
    {
        for (int x = 0; x < LOGO_WIDTH; x++)
        {
            topScreen[(logoY + y) * SCREEN_WIDTH + logoX + x] =
                logo[y * LOGO_WIDTH + x] | 0x8000;
        }
    }

    // INITIAL SCREEN
    consoleDemoInit();
    consoleClear();

    iprintf("\n\n\n\n");
    iprintf("       INK N' JOY R4\n\n");
    iprintf("        PRESS START");

    // WAIT FOR START
    while (1)
    {
        scanKeys();

        if (keysDown() & KEY_START)
            break;

        swiWaitForVBlank();
    }

    // SD CARD CHECK
    consoleClear();

    iprintf("\n\n INKOS R4\n");
    iprintf("\n Checking SD card...\n");

    if (!fatInitDefault())
    {
        consoleClear();
        iprintf("\n SD CARD ERROR!");
        iprintf("\n Card not detected.");

        while (1)
            swiWaitForVBlank();
    }

    // MAIN FOLDERS
    checkFolder("fat:/ROMs");
    checkFolder("fat:/Saves");
    checkFolder("fat:/Emulators");

    // ROM FOLDERS
    checkFolder("fat:/ROMs/NDS");
    checkFolder("fat:/ROMs/GBA");
    checkFolder("fat:/ROMs/GB");
    checkFolder("fat:/ROMs/GBC");
    checkFolder("fat:/ROMs/NES");
    checkFolder("fat:/ROMs/SNES");

    // SAVE FOLDERS
    checkFolder("fat:/Saves/NDS");
    checkFolder("fat:/Saves/GBA");
    checkFolder("fat:/Saves/GB");
    checkFolder("fat:/Saves/GBC");
    checkFolder("fat:/Saves/NES");
    checkFolder("fat:/Saves/SNES");

    // EMULATOR FOLDERS
    checkFolder("fat:/Emulators/GBA");
    checkFolder("fat:/Emulators/GB-GBC");
    checkFolder("fat:/Emulators/NES");
    checkFolder("fat:/Emulators/SNES");

    // SCAN GAMES
    gameCount = 0;

    scanFolder("fat:/ROMs/NDS");
    scanFolder("fat:/ROMs/GBA");
    scanFolder("fat:/ROMs/GB");
    scanFolder("fat:/ROMs/GBC");
    scanFolder("fat:/ROMs/NES");
    scanFolder("fat:/ROMs/SNES");

    // TOP SCREEN GRAPHICS
    drawBackground(topScreen);

    const u16 *title = (const u16 *)titleBitmap;

    for (int y = 0; y < TITLE_HEIGHT; y++)
    {
        for (int x = 0; x < TITLE_WIDTH; x++)
        {
            topScreen[y * SCREEN_WIDTH + x] =
                title[y * TITLE_WIDTH + x] | 0x8000;
        }
    }

    // BOTTOM SCREEN GRAPHICS
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);

    int bottomBg = bgInitSub(3, BgType_Bmp16,
                             BgSize_B16_256x256, 0, 0);

    bgShow(bottomBg);

    u16 *bottomScreen = (u16 *)bgGetGfxPtr(bottomBg);

    drawBackground(bottomScreen);

    // INITIALIZE MENU CONSOLE
    consoleDemoInit();
    drawGameMenu();

    // MAIN LOOP
    while (1)
    {
        scanKeys();

        int keys = keysDown();
        bool redraw = false;

        if (!detailsScreen)
        {
            // GAME LIST NAVIGATION
            if (keys & KEY_UP)
            {
                if (selectedGame > 0)
                {
                    selectedGame--;

                    if (selectedGame < firstVisible)
                        firstVisible = selectedGame;

                    redraw = true;
                }
            }

            if (keys & KEY_DOWN)
            {
                if (selectedGame < gameCount - 1)
                {
                    selectedGame++;

                    if (selectedGame >= firstVisible + MENU_VISIBLE)
                        firstVisible = selectedGame - MENU_VISIBLE + 1;

                    redraw = true;
                }
            }

            // OPEN GAME DETAILS
            if ((keys & KEY_A) && gameCount > 0)
            {
                detailsScreen = true;
                drawGameDetails();
            }

            if (redraw)
                drawGameMenu();
        }
        else
        {
            // BACK TO GAME LIST
            if (keys & KEY_B)
            {
                detailsScreen = false;
                drawGameMenu();
            }

            // CONFIRM PLAY
            if (keys & KEY_START)
            {
                drawPlayMessage();
            }
        }

        swiWaitForVBlank();
    }

    return 0;
}
