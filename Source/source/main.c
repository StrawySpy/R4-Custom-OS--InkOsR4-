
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

    consoleSelect(&bottomConsole);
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

// ROUNDED RECTANGLE
void drawRoundedRect(
    u16 *screen,
    int x, int y,
    int width, int height,
    int radius,
    u16 color)
{
    for (int py = 0; py < height; py++)
    {
        for (int px = 0; px < width; px++)
        {
            int cx = px;
            int cy = py;

            if (px < radius)
                cx = radius;

            if (px >= width - radius)
                cx = width - radius - 1;

            if (py < radius)
                cy = radius;

            if (py >= height - radius)
                cy = height - radius - 1;

            int dx = px - cx;
            int dy = py - cy;

            if (dx * dx + dy * dy <= radius * radius)
            {
                int sx = x + px;
                int sy = y + py;

                if (sx >= 0 && sx < SCREEN_WIDTH &&
                    sy >= 0 && sy < SCREEN_HEIGHT)
                {
                    screen[sy * SCREEN_WIDTH + sx] =
                        color | 0x8000;
                }
            }
        }
    }
}

// TOP SCREEN TITLE IMAGE
void drawTopTitle(void)
{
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
}

// TEMPORARY GAME ICON
void drawGameIcon(void)
{
    // Icon background
    drawRoundedRect(
        topScreen,
        88, 88,
        80, 72,
        10,
        RGB15(5, 12, 27)
    );

    // Cartridge label
    drawRoundedRect(
        topScreen,
        97, 97,
        62, 42,
        5,
        RGB15(10, 23, 31)
    );

    // Small decorative details
    drawRoundedRect(
        topScreen,
        108, 108,
        40, 5,
        2,
        RGB15(31, 31, 31)
    );

    drawRoundedRect(
        topScreen,
        108, 119,
        25, 4,
        2,
        RGB15(20, 25, 31)
    );

    // Cartridge bottom
    drawRoundedRect(
        topScreen,
        110, 145,
        36, 7,
        3,
        RGB15(20, 20, 24)
    );
}

// GAME MENU
void drawGameMenu(void)
{
    consoleSelect(&bottomConsole);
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

// GAME DETAILS - TOP SCREEN
void drawDetailsTop(void)
{
    drawTopTitle();

    drawGameIcon();

    consoleSelect(&topConsole);
    consoleClear();

    consoleSetCursor(&topConsole, 0, 22);
    iprintf(" %s", games[selectedGame].name);
}

// GAME DETAILS - BOTTOM SCREEN
void drawDetailsBottom(void)
{
    drawBackground(bottomScreen);

    // Button shadow
    drawRoundedRect(
        bottomScreen,
        PLAY_X,
        PLAY_Y + 4,
        PLAY_W,
        PLAY_H,
        PLAY_R,
        RGB15(4, 12, 20)
    );

    // Blue PLAY button
    drawRoundedRect(
        bottomScreen,
        PLAY_X,
        PLAY_Y,
        PLAY_W,
        PLAY_H,
        PLAY_R,
        RGB15(5, 15, 29)
    );

    consoleSelect(&bottomConsole);
    consoleClear();

    consoleSetCursor(&bottomConsole, 14, 15);
    iprintf("PLAY");

    consoleSetCursor(&bottomConsole, 3, 21);
    iprintf("PRESS START OR TOUCH PLAY");

    consoleSetCursor(&bottomConsole, 9, 23);
    iprintf("B: BACK");
}

// COMPLETE DETAILS SCREEN
void drawGameDetails(void)
{
    drawDetailsTop();
    drawDetailsBottom();
}

// PLAY MESSAGE
void drawPlayMessage(void)
{
    playMessageScreen = true;

    consoleSelect(&bottomConsole);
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
    // TOP SCREEN GRAPHICS
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int topBg = bgInit(
        3,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    bgShow(topBg);

    setBackdropColor(0x7FFF);

    topScreen = (u16 *)bgGetGfxPtr(topBg);

    // INITIAL LOGO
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

    // BOTTOM SCREEN GRAPHICS
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);

    int bottomBg = bgInitSub(
        3,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    bgShow(bottomBg);

    bottomScreen = (u16 *)bgGetGfxPtr(bottomBg);

    drawBackground(bottomScreen);

    // INITIALIZE TOP AND BOTTOM CONSOLES
    consoleInit(
        &topConsole,
        0,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        true,
        true
    );

    consoleInit(
        &bottomConsole,
        0,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        false,
        true
    );

    // INITIAL SCREEN
    consoleSelect(&bottomConsole);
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

    // INITIAL MENU GRAPHICS
    drawTopTitle();

    consoleSelect(&bottomConsole);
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

            // OPEN DETAILS
            if ((keys & KEY_A) && gameCount > 0)
            {
                detailsScreen = true;
                playMessageScreen = false;

                drawGameDetails();
            }

            if (redraw)
            {
                consoleSelect(&bottomConsole);
                drawGameMenu();
            }
        }
        else
        {
            if (playMessageScreen)
            {
                // RETURN FROM PLAY MESSAGE
                if (keys & KEY_B)
                {
                    playMessageScreen = false;
                    drawGameDetails();
                }
            }
            else
            {
                // BACK TO GAME LIST
                if (keys & KEY_B)
                {
                    detailsScreen = false;

                    drawTopTitle();

                    consoleSelect(&bottomConsole);
                    drawGameMenu();
                }

                // START BUTTON
                if (keys & KEY_START)
                {
                    drawPlayMessage();
                }

                // TOUCHSCREEN PLAY BUTTON
                if (keys & KEY_TOUCH)
                {
                    touchPosition touch;
                    touchRead(&touch);

                    if (touch.px >= PLAY_X &&
                        touch.px <= PLAY_X + PLAY_W &&
                        touch.py >= PLAY_Y &&
                        touch.py <= PLAY_Y + PLAY_H)
                    {
                        drawPlayMessage();
                    }
                }
            }
        }

        swiWaitForVBlank();
    }

    return 0;
}
