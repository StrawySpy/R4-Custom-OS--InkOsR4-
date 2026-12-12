
#include <nds.h>
#include <stdio.h>
#include "logo.h"
#include <fat.h>
#include <sys/stat.h>
#include <errno.h>
#define LOGO_WIDTH  180
#define LOGO_HEIGHT 180
#define SCREEN_WIDTH 256
bool checkFolder(const char *path)
{
    struct stat st;

    // Controlla se la cartella esiste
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
int main(void)
{
    // Schermo superiore: modalità bitmap a 16 bit
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
bgShow(bg);
    // Sfondo bianco
    setBackdropColor(0x7FFF);

    // Posizione centrale del logo
    u16 *screen = (u16 *)bgGetGfxPtr(bg);
    const u16 *source = (const u16 *)logoBitmap;

    int x = (SCREEN_WIDTH - LOGO_WIDTH) / 2;
    int y = (192 - LOGO_HEIGHT) / 2;

for (int row = 0; row < LOGO_HEIGHT; row++)
{
    for (int col = 0; col < LOGO_WIDTH; col++)
    {
        screen[(y + row) * SCREEN_WIDTH + x + col] =
            source[row * LOGO_WIDTH + col] | 0x8000;
    }
}
    // Schermo inferiore: console
    consoleDemoInit();
    consoleClear();

    iprintf("\x1b[12;11HPremi START");

    // Logo inizialmente nascosto dal bianco
    setBrightness(1, 16);
    setBrightness(2, 0);

    // Dissolvenza in entrata
    for (int i = 16; i >= 0; i--)
    {
        setBrightness(1, i);
        swiWaitForVBlank();
    }

    // Attesa del pulsante START
    while (1)
    {
        scanKeys();

        if (keysDown() & KEY_START)
            break;

        swiWaitForVBlank();
    }

    // Dissolvenza in uscita
    for (int i = 0; i <= 16; i++)
    {
        setBrightness(1, i);
        swiWaitForVBlank();
    }

    // Schermata bianca in attesa della HOME
    while (1)
    {
        swiWaitForVBlank();
    }

    return 0;
}
