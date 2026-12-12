
#include <nds.h>
#include <stdio.h>

int main(void)
{
    consoleDemoInit();

    iprintf("\x1b[2J");

    iprintf("\x1b[5;8HINK OS R4");
    iprintf("\x1b[7;5HCustom Nintendo DS OS");

    iprintf("\x1b[11;3HWelcome to InkOsR4!");

    iprintf("\x1b[16;2HPress START to continue");

    while (1)
    {
        scanKeys();
        int keys = keysDown();

        if (keys & KEY_START)
        {
            iprintf("\x1b[18;5HSystem starting...");
        }

        swiWaitForVBlank();
    }

    return 0;
}
