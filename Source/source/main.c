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
