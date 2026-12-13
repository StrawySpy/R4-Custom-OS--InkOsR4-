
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
#define LOGO_WIDTH 180
#define LOGO_HEIGHT 180
#define INK_SCREEN_WIDTH 256
#define MAX_GAMES 100

// STRUTTURA GIOCO
typedef struct
{
    char name[128];
    char path[256];
} Game;

Game games[MAX_GAMES];
int gameCount = 0;

// RICONOSCIMENTO FORMATI ROM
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

// SCANSIONE CARTELLA ROM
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

// CONTROLLO E CREAZIONE CARTELLE
bool checkFolder(const char *path)
{
    struct stat st;

    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return true;

    consoleClear();

    iprintf("\n\n CARTELLA MANCANTE!\n\n");
    iprintf(" %s\n\n", path);
    iprintf(" Vuoi crearla?\n\n");
    iprintf(" A = SI\n");
    iprintf(" B = NO\n");

    while (1)
    {
        scanKeys();
        int keys = keysDown();

        if (keys & KEY_A)
        {
            if (mkdir(path, 0777) == 0)
                return true;

            iprintf("\n Errore nella creazione!");
            return false;
        }

        if (keys & KEY_B)
            return false;

        swiWaitForVBlank();
    }
}

// PROGRAMMA PRINCIPALE
int main(void)
{
    // SCHERMO SUPERIORE
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bg = bgInit(3, BgType_Bmp16,
                    BgSize_B16_256x256, 0, 0);
    bgShow(bg);

    setBackdropColor(0x7FFF);
const u16 *background = (const u16 *)backgroundBitmap;

for (int row = 0; row < 192; row++)
{
    for (int col = 0; col < 256; col++)
    {
        screen[row * 256 + col] =
            background[row * 256 + col] | 0x8000;
    }
}
u16 *screen = (u16 *)bgGetGfxPtr(bg);
const u16 *source = (const u16 *)logoBitmap;

const u16 *background = (const u16 *)backgroundBitmap;

for (int row = 0; row < 192; row++)
{
    for (int col = 0; col < 256; col++)
    {
        screen[row * 256 + col] =
            background[row * 256 + col] | 0x8000;
    }
}

    int x = (INK_SCREEN_WIDTH - LOGO_WIDTH) / 2;
    int y = (192 - LOGO_HEIGHT) / 2;

    for (int row = 0; row < LOGO_HEIGHT; row++)
    {
        for (int col = 0; col < LOGO_WIDTH; col++)
        {
            screen[(y + row) * INK_SCREEN_WIDTH + x + col] =
                source[row * LOGO_WIDTH + col] | 0x8000;
        }
    }

    // SCHERMO INFERIORE
    consoleDemoInit();
    consoleClear();

    iprintf("\x1b[12;11HPremi START");

    // DISSOLVENZA IN ENTRATA
    setBrightness(1, 16);

    for (int i = 16; i >= 0; i--)
    {
        setBrightness(1, i);
        swiWaitForVBlank();
    }

    // ATTESA START
    while (1)
    {
        scanKeys();

        if (keysDown() & KEY_START)
            break;

        swiWaitForVBlank();
    }

    // DISSOLVENZA IN USCITA
    for (int i = 0; i <= 16; i++)
    {
        setBrightness(1, i);
        swiWaitForVBlank();
    }

    // INIZIALIZZAZIONE MICROSD
    consoleClear();

    iprintf("\n\n INKOS R4\n");
    iprintf("\n Controllo microSD...\n");

    if (!fatInitDefault())
    {
        consoleClear();
        iprintf("\n ERRORE MICROSD!");
        iprintf("\n Scheda non rilevata.");

        while (1)
            swiWaitForVBlank();
    }

    // CARTELLE PRINCIPALI
    checkFolder("fat:/ROMs");
    checkFolder("fat:/Saves");
    checkFolder("fat:/Emulators");

    // CARTELLE ROM
    checkFolder("fat:/ROMs/NDS");
    checkFolder("fat:/ROMs/GBA");
    checkFolder("fat:/ROMs/GB");
    checkFolder("fat:/ROMs/GBC");
    checkFolder("fat:/ROMs/NES");
    checkFolder("fat:/ROMs/SNES");

    // CARTELLE SALVATAGGI
    checkFolder("fat:/Saves/NDS");
    checkFolder("fat:/Saves/GBA");
    checkFolder("fat:/Saves/GB");
    checkFolder("fat:/Saves/GBC");
    checkFolder("fat:/Saves/NES");
    checkFolder("fat:/Saves/SNES");

    // CARTELLE EMULATORI
    checkFolder("fat:/Emulators/GBA");
    checkFolder("fat:/Emulators/GB-GBC");
    checkFolder("fat:/Emulators/NES");
    checkFolder("fat:/Emulators/SNES");

    // SCANSIONE ROM
    scanFolder("fat:/ROMs/NDS");
    scanFolder("fat:/ROMs/GBA");
    scanFolder("fat:/ROMs/GB");
    scanFolder("fat:/ROMs/GBC");
    scanFolder("fat:/ROMs/NES");
    scanFolder("fat:/ROMs/SNES");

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

    return 0;
}
