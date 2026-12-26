#include <cmath>
#include <raylib.h>

#define MAP_W 10
#define MAP_H 10

int main() {
    InitWindow(1024, 800, "Qwortly's raycasting game");
    ToggleFullscreen();
    DisableCursor();

    float speed = 2.5f, sensitivity = 50.0f;

    int map[MAP_W][MAP_H] = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 3, 1, 1, 0, 0, 0, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 2, 0, 0, 0, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}
    };

    float ppx = 4.0f, ppy = 6.0f;
    float angle = 0.0f;

    //pre-defined
    float dirX, dirY;
    float planeX, planeY;
    float camX, rayDirX, rayDirY, deltaDistX, deltaDistY;
    float sideDistX, sideDistY;
    float dist;

    int stepX, stepY, hit, side;
    int drawStart, drawEnd, lineHeight;

    Color color;

    while(!WindowShouldClose()) {
        ClearBackground(BLACK);
        BeginDrawing();

        dirX = cosf(DEG2RAD * angle);
        dirY = sinf(DEG2RAD * angle);

        if(IsKeyDown(KEY_W)) {
            ppx += dirX * speed * GetFrameTime();
            ppy += dirY * speed * GetFrameTime();
        }
        if(IsKeyDown(KEY_S)) {
            ppx -= dirX * speed * GetFrameTime();
            ppy -= dirY * speed * GetFrameTime();
        }

        if(IsKeyDown(KEY_A)) {
            ppx += cosf(DEG2RAD * (angle - 90)) * speed * GetFrameTime();
            ppy += sinf(DEG2RAD * (angle - 90)) * speed * GetFrameTime();
        }
        if(IsKeyDown(KEY_D)) {
            ppx -= cosf(DEG2RAD * (angle - 90)) * speed * GetFrameTime();
            ppy -= sinf(DEG2RAD * (angle - 90)) * speed * GetFrameTime();
        }

        angle += GetMouseDelta().x * sensitivity * GetFrameTime();

        for(int x = 0; x < GetScreenWidth(); ++x) {
            hit = 0;

            camX = 2.0f * x / GetScreenWidth() - 1.0f;
            rayDirX = dirX + planeX * camX;
            rayDirY = dirY + planeY * camX;

            deltaDistX = rayDirX == 0 ? 1e30 : std::fabs(1.0f / rayDirX);
            deltaDistY = rayDirY == 0 ? 1e30 : std::fabs(1.0f / rayDirY);

            stepX = rayDirX < 0 ? -1 : 1;
            stepY = rayDirY < 0 ? -1 : 1;

            int mapX = std::floor(ppx), mapY = std::floor(ppy);

            sideDistX = rayDirX < 0 ? (ppx - mapX) * deltaDistX : (mapX + 1 - ppx) * deltaDistX;
            sideDistY = rayDirY < 0 ? (ppy - mapY) * deltaDistY : (mapY + 1 - ppy) * deltaDistY;

            planeX = -dirY * 1.0f;
            planeY = dirX * 1.0f;

            while(!hit) {
                if(sideDistX < sideDistY) {
                    sideDistX += deltaDistX;
                    mapX += stepX;
                    side = 0;
                } else {
                    sideDistY += deltaDistY;
                    mapY += stepY;
                    side = 1;
                }
                if(map[mapX][mapY] > 0) hit = map[mapX][mapY];
            }

            dist = side == 0 ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);

            lineHeight = (int)(GetScreenHeight() / dist);

            drawStart = -lineHeight / 2 + GetScreenHeight() / 2;
            if(drawStart < 0) drawStart = 0;

            drawEnd = lineHeight / 2 + GetScreenHeight() / 2;
            if(drawEnd >= GetScreenHeight()) drawEnd = GetScreenHeight() - 1;

            switch(map[mapX][mapY]) {
                case 1: color = { 0, 200, 0, 255 }; break;
                case 2: color = { 0, 0, 200, 255 }; break;
                default: color = { 200, 0, 200, 255 }; break;
            }

            if(side == 1) { color.r /= 1.5; color.g /= 1.5; color.b /= 1.5; }
            DrawRectangle(x, drawStart, 1, drawEnd - drawStart, color);
        }

        EndDrawing();
    }

    return 0;
}
