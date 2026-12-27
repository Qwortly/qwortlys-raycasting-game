#include <cmath>
#include <algorithm>
#include <raylib.h>

#define MAP_W 20
#define MAP_H 20

float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

int main() {
    InitWindow(1024, 800, "Qwortly's raycasting game");
    ToggleFullscreen();
    DisableCursor();

    float speed = 2.5f, sensitivity = 70.0f;

    float zBuffer[GetScreenWidth()];

    int map[MAP_W][MAP_H] = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 2, 2, 2, 1},
        {1, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 3, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 2, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 6, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 2, 1, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1}
    };

    float ppx = 4.5f, ppy = 6.5f;
    float angle = 0.0f;
    float angleX = 150.0f;

    float fov = 120.0f;
    float targetFov = 120.0f;
    float fovScale = 1.0f;

    float targetAngle = 0.0f;
    float targetAngleX = 150.0f;

    //pre-defined
    float dirX, dirY;
    float planeX, planeY;
    float camX, rayDirX, rayDirY, deltaDistX, deltaDistY;
    float sideDistX, sideDistY;
    float dist;

    int stepX, stepY, hit, side;
    int drawStart, drawEnd, lineHeight;

    float scroll;

    Color color;

    while(!WindowShouldClose()) {
        ClearBackground(SKYBLUE);
        BeginDrawing();

        dirX = cosf(DEG2RAD * angle);
        dirY = sinf(DEG2RAD * angle);
        planeX = -dirY * fovScale;
        planeY = dirX * fovScale;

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
        if(IsKeyPressed(KEY_LEFT_SHIFT)) {
            speed = 5;
            targetFov += 20;
        }
        if(IsKeyReleased(KEY_LEFT_SHIFT)) {
            speed = 2.5;
            targetFov -= 20;
        }

        targetAngle += GetMouseDelta().x * sensitivity * GetFrameTime();
        targetAngleX += GetMouseDelta().y * sensitivity * GetFrameTime();

        scroll = GetMouseWheelMove();

        targetFov -= scroll * 4;
        targetFov = std::clamp(targetFov, 15.0f, 175.0f);

        float t = 1.0f - expf(-22 * GetFrameTime());

        fov = lerp(fov, targetFov, t);

        fovScale = tanf(DEG2RAD * fov / 2);

        angle = lerp(angle, targetAngle, t);
        angleX = lerp(angleX, targetAngleX, t);

        DrawRectangle(0, (float)GetScreenHeight() / 2 - angleX * 10, GetScreenWidth(), GetScreenHeight() + angleX * 10, DARKGREEN);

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

            lineHeight = (int)(GetScreenHeight() / (dist * fovScale));

            drawStart = -lineHeight / 2 + GetScreenHeight() / 2;
            if(hit == 6) drawStart = -lineHeight + GetScreenHeight() / 2;
            if(drawStart < 0) drawStart = 0;

            drawEnd = lineHeight / 2 + GetScreenHeight() / 2;
            if(drawEnd >= GetScreenHeight()) drawEnd = GetScreenHeight() - 1;

            switch(map[mapX][mapY]) {
                case 1: color = { 0, 200, 0, 255 }; break;
                case 2: color = { 0, 0, 200, 255 }; break;
                case 4: color = { 200, 0, 0, 255 }; break;
                case 5: color = { 200, 200, 200, 255 }; break;
                case 6: color = { 100, 200, 255, 255 }; break;
                default: color = { 200, 0, 200, 255 }; break;
            }

            if(side == 1) { color.r /= 1.5; color.g /= 1.5; color.b /= 1.5; }
            drawStart -= angleX * 10;
            drawEnd -= angleX * 10;
            DrawRectangle(x, drawStart, 1, drawEnd - drawStart, color);
        }
        EndDrawing();
    }

    return 0;
}
