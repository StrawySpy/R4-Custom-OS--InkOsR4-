
#include <nds.h>
#include <stdio.h>
#include <stdbool.h>
#include <strings.h>
#include <string.h>
#include <fat.h>
#include <sys/stat.h>
#include <dirent.h>
#include "nds_loader_arm9.h"
#include "logo.h"
#include "background.h"
#include "title.h"

#include "gba_icon.h"
#include "gb_icon.h"
#include "gbc_icon.h"
#include "nes_icon.h"
#include "snes_icon.h"

#define LOGO_WIDTH 180
#define LOGO_HEIGHT 180
#define TITLE_WIDTH 256
#define TITLE_HEIGHT 80

#define MAX_GAMES 100
#define MENU_VISIBLE 8

#define PLAY_X 80
#define PLAY_Y 100
#define PLAY_W 96
#define PLAY_H 40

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


// --------------------------------------------------
// TOP BACKGROUND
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
// TOP TITLE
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
// GAME ICONS
// --------------------------------------------------

#define GAME_ICON_SIZE 32

static const u16 *getCustomGameIcon(const char *path)
{
    const char *ext = strrchr(path, '.');

    if (ext == NULL)
        return NULL;

    if (strcasecmp(ext, ".gba") == 0)
        return (const u16 *)gba_iconBitmap;

    if (strcasecmp(ext, ".gb") == 0)
        return (const u16 *)gb_iconBitmap;

    if (strcasecmp(ext, ".gbc") == 0)
        return (const u16 *)gbc_iconBitmap;

    if (strcasecmp(ext, ".nes") == 0)
        return (const u16 *)nes_iconBitmap;

    if (strcasecmp(ext, ".sfc") == 0 ||
        strcasecmp(ext, ".smc") == 0)
        return (const u16 *)snes_iconBitmap;

    return NULL;
}


// --------------------------------------------------
// NDS BANNER ICON
// --------------------------------------------------

static bool drawNdsBannerIcon(const char *path, int x, int y)
{
    FILE *file = fopen(path, "rb");

    if (file == NULL)
        return false;

    u32 bannerOffset = 0;

    if (fseek(file, 0x68, SEEK_SET) != 0 ||
        fread(&bannerOffset, sizeof(bannerOffset), 1, file) != 1 ||
        bannerOffset == 0)
    {
        fclose(file);
        return false;
    }

    u8 iconData[512];
    u16 palette[16];

    if (fseek(file, (long)(bannerOffset + 0x20), SEEK_SET) != 0 ||
        fread(iconData, 1, sizeof(iconData), file) != sizeof(iconData))
    {
        fclose(file);
        return false;
    }

    if (fseek(file, (long)(bannerOffset + 0x220), SEEK_SET) != 0 ||
        fread(palette, sizeof(u16), 16, file) != 16)
    {
        fclose(file);
        return false;
    }

    fclose(file);

    for (int py = 0; py < GAME_ICON_SIZE; py++)
    {
        for (int px = 0; px < GAME_ICON_SIZE; px++)
        {
            int tileNumber = (py / 8) * 4 + (px / 8);
            int pixelInTile = (py % 8) * 8 + (px % 8);
            int byteIndex = tileNumber * 32 + pixelInTile / 2;

            u8 packed = iconData[byteIndex];

            int colorIndex =
                (pixelInTile & 1) ? (packed >> 4) : (packed & 0x0F);

            if (colorIndex == 0)
                continue;

            int sx = x + px;
            int sy = y + py;

            if (sx >= 0 && sx < 256 &&
                sy >= 0 && sy < 192)
            {
                topScreen[sy * 256 + sx] =
                    (palette[colorIndex] & 0x7FFF) | 0x8000;
            }
        }
    }

    return true;
}


// --------------------------------------------------
// DRAW CUSTOM ICON
// --------------------------------------------------

static void drawCustomGameIcon(const u16 *bitmap, int x, int y)
{
    if (bitmap == NULL)
        return;

    for (int py = 0; py < GAME_ICON_SIZE; py++)
    {
        for (int px = 0; px < GAME_ICON_SIZE; px++)
        {
            int sx = x + px;
            int sy = y + py;

            if (sx >= 0 && sx < 256 &&
                sy >= 0 && sy < 192)
            {
                topScreen[sy * 256 + sx] =
                    (bitmap[py * GAME_ICON_SIZE + px] & 0x7FFF) | 0x8000;
            }
        }
    }
}


// --------------------------------------------------
// DRAW GAME ICON
// --------------------------------------------------

void drawGameIcon(void)
{
    if (gameCount <= 0 ||
        selectedGame < 0 ||
        selectedGame >= gameCount)
        return;

    const int iconX = 112;
    const int iconY = 104;

    drawRoundedRect(
        topScreen,
        iconX - 8,
        iconY - 8,
        48,
        48,
        6,
        RGB15(5, 12, 27)
    );

    const char *path = games[selectedGame].path;
    const char *ext = strrchr(path, '.');

    // Nintendo DS: icona originale dal banner della ROM.
    if (ext != NULL && strcasecmp(ext, ".nds") == 0)
    {
        if (drawNdsBannerIcon(path, iconX, iconY))
            return;

        drawRoundedRect(
            topScreen,
            iconX,
            iconY,
            32,
            32,
            3,
            RGB15(18, 18, 24)
        );

        return;
    }

    // Altre console: icone PNG personalizzate.
    const u16 *customIcon = getCustomGameIcon(path);

    if (customIcon != NULL)
    {
        drawCustomGameIcon(customIcon, iconX, iconY);
        return;
    }

    // Icona di riserva.
    drawRoundedRect(
        topScreen,
        iconX,
        iconY,
        32,
        32,
        3,
        RGB15(18, 18, 24)
    );
}


// --------------------------------------------------
// SELECTED GAME PREVIEW - TOP SCREEN
// --------------------------------------------------

void drawSelectedGamePreview(void)
{
    if (gameCount <= 0)
        return;

    drawGameIcon();

    consoleSelect(&topConsole);

    topConsole.cursorX = 0;
    topConsole.cursorY = 23;

    iprintf("%.30s", games[selectedGame].name);
}


// --------------------------------------------------
// GAME MENU
// --------------------------------------------------

void drawGameMenu(void)
{
    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("          INKOS R4\n");
    iprintf("--------------------------------\n\n");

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

        iprintf("\n--------------------------------\n");
        iprintf("UP/DOWN: SELECT\n");
        iprintf("A: GAME DETAILS\n");
    }
}


// --------------------------------------------------
// DETAILS - TOP SCREEN
// --------------------------------------------------

void drawDetailsTop(void)
{
    drawTopTitle();

    drawSelectedGamePreview();
}


// --------------------------------------------------
// DETAILS - BOTTOM SCREEN
// --------------------------------------------------

void drawDetailsBottom(void)
{
    consoleSelect(&bottomConsole);
    consoleClear();

    iprintf("\n\n\n");
    iprintf("       GAME DETAILS\n\n\n\n");

    iprintf("          [ PLAY ]\n\n\n");

    iprintf("   PRESS START OR TOUCH PLAY\n\n");
    iprintf("          B: BACK\n");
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
    if (gameCount <= 0 ||
        selectedGame < 0 ||
        selectedGame >= gameCount)
        return;

    const char *path = games[selectedGame].path;
    const char *ext = strrchr(path, '.');

    playMessageScreen = true;

    consoleSelect(&bottomConsole);
    consoleClear();

    if (ext != NULL && strcasecmp(ext, ".nds") == 0)
    {
        iprintf("\n\n     INKOS R4\n\n");
        iprintf("Loading game...\n\n");
        iprintf("%.30s\n", games[selectedGame].name);

        swiWaitForVBlank();

        const char *args[] = { path };
        int result = runNdsFile(path, 1, args);

        // Se il loader ritorna, l'avvio non è riuscito.
        consoleClear();
        iprintf("\nNDS LAUNCH ERROR\n\n");
        iprintf("Error code: %d\n\n", result);
        iprintf("Press B to go back.");
    }
    else
    {
        iprintf("\n\nEmulator required.\n\n");
        iprintf("Not connected yet.\n\n");
        iprintf("Press B to go back.");
    }
}

// --------------------------------------------------
// LOGO SPLASH
// --------------------------------------------------

void drawLogoSplash(void)
{
    const u16 *logo = (const u16 *)logoBitmap;

    int logoX = (256 - LOGO_WIDTH) / 2;
    int logoY = (192 - LOGO_HEIGHT) / 2;

    for (int y = 0; y < 256; y++)
    {
        for (int x = 0; x < 256; x++)
        {
            topScreen[y * 256 + x] =
                RGB15(31, 31, 31) | 0x8000;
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

    for (int i = 0; i < 120; i++)
    {
        swiWaitForVBlank();
    }
}


// --------------------------------------------------
// MAIN PROGRAM
// --------------------------------------------------

int main(void)
{
    // ----------------------------------------------
    // MAIN SCREEN: BITMAP ON VRAM B
    // CONSOLE ON VRAM A
    // ----------------------------------------------

    videoSetMode(MODE_5_2D);

    vramSetBankA(VRAM_A_MAIN_BG_0x06000000);
    vramSetBankB(VRAM_B_MAIN_BG_0x06020000);

    int topBg = bgInit(
        3,
        BgType_Bmp16,
        BgSize_B16_256x256,
        8,
        0
    );

    bgShow(topBg);

    setBackdropColor(0x7FFF);

    topScreen = (u16 *)bgGetGfxPtr(topBg);


    // ----------------------------------------------
    // SUB SCREEN: TEXT CONSOLE ONLY
    // ----------------------------------------------

    videoSetModeSub(MODE_0_2D);

    vramSetBankC(VRAM_C_SUB_BG);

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


    // ----------------------------------------------
    // TOP CONSOLE
    // ----------------------------------------------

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


    // ----------------------------------------------
    // LOGO
    // ----------------------------------------------

    drawLogoSplash();


    // ----------------------------------------------
    // MICROSD
    // ----------------------------------------------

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


    // ----------------------------------------------
    // ROOT FOLDERS
    // ----------------------------------------------

    checkFolder("fat:/ROMs");
    checkFolder("fat:/Saves");
    checkFolder("fat:/Emulators");


    // ----------------------------------------------
    // ROM FOLDERS
    // ----------------------------------------------

    checkFolder("fat:/ROMs/NDS");
    checkFolder("fat:/ROMs/GBA");
    checkFolder("fat:/ROMs/GB");
    checkFolder("fat:/ROMs/GBC");
    checkFolder("fat:/ROMs/NES");
    checkFolder("fat:/ROMs/SNES");


    // ----------------------------------------------
    // SAVE FOLDERS
    // ----------------------------------------------

    checkFolder("fat:/Saves/NDS");
    checkFolder("fat:/Saves/GBA");
    checkFolder("fat:/Saves/GB");
    checkFolder("fat:/Saves/GBC");
    checkFolder("fat:/Saves/NES");
    checkFolder("fat:/Saves/SNES");


    // ----------------------------------------------
    // EMULATOR FOLDERS
    // ----------------------------------------------

    checkFolder("fat:/Emulators/GBA");
    checkFolder("fat:/Emulators/GB-GBC");
    checkFolder("fat:/Emulators/NES");
    checkFolder("fat:/Emulators/SNES");


    // ----------------------------------------------
    // SCAN GAMES
    // ----------------------------------------------

    gameCount = 0;

    scanFolder("fat:/ROMs/NDS");
    scanFolder("fat:/ROMs/GBA");
    scanFolder("fat:/ROMs/GB");
    scanFolder("fat:/ROMs/GBC");
    scanFolder("fat:/ROMs/NES");
    scanFolder("fat:/ROMs/SNES");


    // ----------------------------------------------
    // INITIAL MENU
    // ----------------------------------------------

    drawTopTitle();
    drawGameMenu();
    drawSelectedGamePreview();


    // ----------------------------------------------
    // MAIN LOOP
    // ----------------------------------------------

    while (1)
    {
        scanKeys();

        int keys = keysDown();

        if (!detailsScreen)
        {
            // MOVE UP

            if (keys & KEY_UP)
            {
                if (selectedGame > 0)
                {
                    selectedGame--;

                    if (selectedGame < firstVisible)
                        firstVisible = selectedGame;

                    drawGameMenu();
                    drawSelectedGamePreview();
                }
            }


            // MOVE DOWN

            if (keys & KEY_DOWN)
            {
                if (selectedGame < gameCount - 1)
                {
                    selectedGame++;

                    if (selectedGame >= firstVisible + MENU_VISIBLE)
                    {
                        firstVisible =
                            selectedGame - MENU_VISIBLE + 1;
                    }

                    drawGameMenu();
                    drawSelectedGamePreview();
                }
            }


            // OPEN DETAILS

            if ((keys & KEY_A) && gameCount > 0)
            {
                detailsScreen = true;
                playMessageScreen = false;

                drawGameDetails();
            }
        }
        else
        {
            if (playMessageScreen)
            {
                if (keys & KEY_B)
                {
                    playMessageScreen = false;
                    drawGameDetails();
                }
            }
            else
            {
                // BACK TO MENU

                if (keys & KEY_B)
                {
                    detailsScreen = false;

                    drawTopTitle();
                    drawGameMenu();
                    drawSelectedGamePreview();
                }


                // START

                if (keys & KEY_START)
                {
                    drawPlayMessage();
                }


                // TOUCH PLAY BUTTON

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
