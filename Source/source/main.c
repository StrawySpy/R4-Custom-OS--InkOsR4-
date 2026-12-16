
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


// --------------------------------------------------
// BACKGROUND
// --------------------------------------------------

void drawBackground(u16 *screen)
{
    const u16 *background = (const u16 *)backgroundBitmap;

    for (int y = 0; y < 192; y++)
    {
        for (int x = 0; x < 256; x++)
        {
            screen[y * 256 + x] =
                background[y * 256 + x] | 0x8000;
        }
    }
}


// --------------------------------------------------
// ROUNDED RECTANGLE
// --------------------------------------------------

void drawRoundedRect(
    u16 *screen,
    int x,
    int y,
    int w,
    int h,
    int radius,
    u16 color
)
{
    if (radius < 0)
        radius = 0;

    if (radius > w / 2)
        radius = w / 2;

    if (radius > h / 2)
        radius = h / 2;

    for (int py = 0; py < h; py++)
    {
        for (int px = 0; px < w; px++)
        {
            int dx = 0;
            int dy = 0;

            if (px < radius)
                dx = radius - px - 1;
            else if (px >= w - radius)
                dx = px - (w - radius);

            if (py < radius)
                dy = radius - py - 1;
            else if (py >= h - radius)
                dy = py - (h - radius);

            if (dx * dx + dy * dy <= radius * radius)
            {
                int sx = x + px;
                int sy = y + py;

                if (sx >= 0 && sx < 256 &&
                    sy >= 0 && sy < 192)
                {
                    screen[sy * 256 + sx] =
                        color | 0x8000;
                }
            }
        }
    }
}


// --------------------------------------------------
// ROM FORMAT DETECTION
// --------------------------------------------------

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


// --------------------------------------------------
// GAME SCANNER
// --------------------------------------------------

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

        snprintf(
            fullPath,
            sizeof(fullPath),
            "%s/%s",
            folder,
            entry->d_name
        );

        struct stat st;

        if (stat(fullPath, &st) != 0 ||
            !S_ISREG(st.st_mode))
            continue;

        if (!isRomFile(entry->d_name))
            continue;

        if (gameCount >= MAX_GAMES)
            break;

        strncpy(
            games[gameCount].name,
            entry->d_name,
            sizeof(games[gameCount].name) - 1
        );

        games[gameCount].name[
            sizeof(games[gameCount].name) - 1
        ] = '\0';

        strncpy(
            games[gameCount].path,
            fullPath,
            sizeof(games[gameCount].path) - 1
        );

        games[gameCount].path[
            sizeof(games[gameCount].path) - 1
        ] = '\0';

        gameCount++;
    }

    closedir(dir);
}


// --------------------------------------------------
// FOLDER CHECKER
// --------------------------------------------------

void checkFolder(const char *folder)
{
    struct stat st;

    if (stat(folder, &st) == 0 &&
        S_ISDIR(st.st_mode))
        return;

    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("FOLDER NOT FOUND\n\n");
    iprintf("%s\n\n", folder);
    iprintf("A: CREATE FOLDER\n");
    iprintf("B: SKIP");

    while (1)
    {
        scanKeys();

        int keys = keysDown();

        if (keys & KEY_A)
        {
            mkdir(folder, 0777);
            break;
        }

        if (keys & KEY_B)
            break;

        swiWaitForVBlank();
    }
}


// --------------------------------------------------
// TOP SCREEN TITLE IMAGE
// --------------------------------------------------

void drawTopTitle(void)
{
    drawBackground(topScreen);

    const u16 *title = (const u16 *)titleBitmap;

    for (int y = 0; y < TITLE_HEIGHT; y++)
    {
        for (int x = 0; x < TITLE_WIDTH; x++)
        {
            topScreen[y * 256 + x] =
                title[y * TITLE_WIDTH + x] | 0x8000;
        }
    }

    consoleSelect(&topConsole);
    consoleClear();
}


// --------------------------------------------------
// TEMPORARY GAME ICON
// --------------------------------------------------

void drawGameIcon(void)
{
    drawRoundedRect(
        topScreen,
        88, 88,
        80, 72,
        10,
        RGB15(5, 12, 27)
    );

    drawRoundedRect(
        topScreen,
        97, 97,
        62, 42,
        5,
        RGB15(10, 23, 31)
    );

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

    drawRoundedRect(
        topScreen,
        110, 145,
        36, 7,
        3,
        RGB15(20, 20, 24)
    );
}


// --------------------------------------------------
// GAME MENU
// --------------------------------------------------

void drawGameMenu(void)
{
    drawBackground(bottomScreen);

    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("       INKOS R4\n");
    iprintf("------------------------------\n\n");

    if (gameCount == 0)
    {
        iprintf("No games found.\n\n");
        iprintf("Put ROM files inside\n");
        iprintf("the ROMs folders.");
    }
    else
    {
        for (int i = 0; i < MENU_VISIBLE; i++)
        {
            int index = firstVisible + i;

            if (index >= gameCount)
                break;

            iprintf(
                "%c %s\n",
                index == selectedGame ? '>' : ' ',
                games[index].name
            );
        }

        iprintf("\n------------------------------\n");
        iprintf("UP/DOWN: SELECT\n");
        iprintf("A: GAME DETAILS");
    }
}


// --------------------------------------------------
// GAME DETAILS - TOP SCREEN
// --------------------------------------------------

void drawDetailsTop(void)
{
    drawTopTitle();

    drawGameIcon();

    consoleSelect(&topConsole);

    topConsole.cursorX = 0;
    topConsole.cursorY = 22;

    iprintf(" %.30s", games[selectedGame].name);
}


// --------------------------------------------------
// GAME DETAILS - BOTTOM SCREEN
// --------------------------------------------------

void drawDetailsBottom(void)
{
    drawBackground(bottomScreen);

    drawRoundedRect(
        bottomScreen,
        PLAY_X,
        PLAY_Y + 4,
        PLAY_W,
        PLAY_H,
        PLAY_R,
        RGB15(4, 12, 20)
    );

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

    bottomConsole.cursorX = 14;
    bottomConsole.cursorY = 15;

    iprintf("PLAY");

    bottomConsole.cursorX = 3;
    bottomConsole.cursorY = 21;

    iprintf("PRESS START OR TOUCH PLAY");

    bottomConsole.cursorX = 9;
    bottomConsole.cursorY = 23;

    iprintf("B: BACK");
}


// --------------------------------------------------
// COMPLETE DETAILS SCREEN
// --------------------------------------------------

void drawGameDetails(void)
{
    drawDetailsTop();
    drawDetailsBottom();
}


// --------------------------------------------------
// PLAY MESSAGE
// --------------------------------------------------

void drawPlayMessage(void)
{
    playMessageScreen = true;

    drawBackground(bottomScreen);

    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("     GAME LAUNCHER\n\n");
    iprintf(" Selected game:\n\n");
    iprintf(" %.30s\n\n", games[selectedGame].name);
    iprintf(" Game loading is\n");
    iprintf(" not implemented yet.\n\n");
    iprintf(" Press B to go back.");
}


// --------------------------------------------------
// MAIN PROGRAM
// --------------------------------------------------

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

    int logoX = (256 - LOGO_WIDTH) / 2;
    int logoY = (192 - LOGO_HEIGHT) / 2;

    for (int y = 0; y < 192; y++)
    {
        for (int x = 0; x < 256; x++)
        {
            topScreen[y * 256 + x] = 0xFFFF;
        }
    }

    for (int y = 0; y < LOGO_HEIGHT; y++)
    {
        for (int x = 0; x < LOGO_WIDTH; x++)
        {
            topScreen[
                (logoY + y) * 256 + logoX + x
            ] = logo[y * LOGO_WIDTH + x] | 0x8000;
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


    // INITIALIZE CONSOLES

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


    // INITIALIZE MICROSD

    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("INKOS R4\n\n");
    iprintf("Initializing microSD...");

    if (!fatInitDefault())
    {
        consoleClear();

        iprintf("MICROSD NOT DETECTED\n\n");
        iprintf("Check your microSD card.");

        while (1)
            swiWaitForVBlank();
    }


    // ROOT FOLDERS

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
                        firstVisible =
                            selectedGame - MENU_VISIBLE + 1;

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
