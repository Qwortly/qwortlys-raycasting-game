#include <cstring>
#include <cmath>
#include <algorithm>
#include <string>
#include <raylib.h>
#include <enet/enet.h>

#define MAP_W 40
#define MAP_H 40

//Multiplayer settings
#define PORT 8080
#define IS_HOST 1
#define MAX_PLAYERS
#define HOST_IP "192.168.0.101"
//====================

float lerp(float a, float b, float t) { return a + t * (b - a); }

struct Player { float x, y; };
typedef struct { float x, y; Color color; } PlayerData;

ENetHost* net_host = NULL;
ENetPeer* net_peer = NULL;
PlayerData sPlayer = { 0 };
bool connected = false;
bool n_edit_ip = false;

void nInit() {
    enet_initialize();
    if(IS_HOST) {
        ENetAddress addr = { ENET_HOST_ANY, PORT };
        net_host = enet_host_create(&addr, 1, 2, 0, 0);
    } else {
        net_host = enet_host_create(NULL, 1, 1, 2, 0);
        ENetAddress addr;
        enet_address_set_host(&addr, HOST_IP);
        addr.port = PORT;
        net_peer = enet_host_connect(net_host, &addr, 2, 0);
    }
}

void nUpdate(float fppx, float fppy, Color fpc) {
    if(!net_host) return;
    ENetEvent e;
    while(enet_host_service(net_host, &e, 0) > 0) {
        if(e.type == ENET_EVENT_TYPE_CONNECT) {
            net_peer = e.peer;
            connected = true;
        } else if(e.type == ENET_EVENT_TYPE_RECEIVE) {
            if(e.packet->dataLength == sizeof(PlayerData)) {
                memcpy(&sPlayer, e.packet->data, e.packet->dataLength);
                connected= true;
            }
            enet_packet_destroy(e.packet);
        } else if(e.type == ENET_EVENT_TYPE_DISCONNECT) {
            connected = false;
            net_peer = NULL;
        }
    }
    if(net_peer) {
        PlayerData fp = { fppx, fppy, fpc };
        enet_peer_send(net_peer, 0, enet_packet_create(&fp, sizeof(fp), ENET_PACKET_FLAG_UNSEQUENCED));
    }
}

int main() {
    InitWindow(1024, 800, "Qwortly's raycasting game");
    ToggleFullscreen();
    DisableCursor();

    nInit();

    Image dox = LoadImage("dox.png");
    if(dox.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
        ImageFormat(&dox, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

    Texture2D doxt = LoadTextureFromImage(dox);
    doxt.width /= 2.f;
    doxt.height /= 2.f;

    float speed = 2.5f, sensitivity = 150.0f;

    int map[MAP_W][MAP_H] = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 2, 2, 2, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 4, 4, 4, 7, 7, 7},
        {1, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 3, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 4, 1, 1, 4, 2, 1, 0, 0, 0, 0, 0, 1, 2, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 2, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 5, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 6, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 2},
        {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 2, 0, 0, 0, 0, 0, 3, 0, 1, 1, 5, 5, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 5, 5, 5, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 4, 0, 2, 5, 5, 0, 0, 5, 5, 0, 5, 5, 0, 5, 5, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 3, 0, 3, 3, 3, 3, 3},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 5},
        {1, 2, 1, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 2, 2, 2, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 4, 4, 4, 7, 7, 7},
        {1, 0, 0, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 3, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 4, 1, 1, 4, 2, 1, 0, 0, 0, 0, 0, 1, 2, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 2, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 5, 1},
        {1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 2},
        {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 2, 0, 0, 0, 0, 0, 3, 0, 1, 1, 5, 5, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 3, 0, 0, 5, 5, 5, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 4, 0, 2, 5, 5, 0, 0, 5, 5, 0, 5, 5, 0, 5, 5, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 3, 0, 3, 3, 3, 3, 3},
        {1, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 5},
        {1, 2, 1, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 5, 1, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5}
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
    Player sPlr { 4.5f, 6.5f };

    Color pColor = { 0, 0, 255, 255 };

    //relative to player 1 position from player 2
    float rpx, rpy;

    //distance to player 2
    float dtp;

    float invDet;
    float transformX, transformY;

    int screenX;

    float zBuffer[GetScreenWidth()];

    float sunSize = 100;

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

        nUpdate(ppx, ppy, pColor);
        sPlr.x = sPlayer.x;
        sPlr.y = sPlayer.y;

        rpx = sPlr.x - ppx;
        rpy = sPlr.y - ppy;

        dtp = std::sqrt(rpx * rpx + rpy * rpy);
        float size = dtp > 0 ? 1 / dtp : 1;

        targetAngle += GetMouseDelta().x * sensitivity * GetFrameTime();
        targetAngleX += GetMouseDelta().y * sensitivity * GetFrameTime();

        if(targetAngle < 360) { targetAngle += 360; angle += 360; }
        if(targetAngle > 360) { targetAngle -= 360; angle -= 360; }
        targetAngleX = std::clamp(targetAngleX, -120.0f, 90.0f);

        scroll = GetMouseWheelMove();

        targetFov -= scroll * 4;
        targetFov = std::clamp(targetFov, 15.0f, 175.0f);

        float t = 1.0f - expf(-22 * GetFrameTime());

        fov = lerp(fov, targetFov, t);

        fovScale = tanf(DEG2RAD * fov / 2);

        angle = lerp(angle, targetAngle, t);
        angleX = lerp(angleX, targetAngleX, t);

        DrawRectangle(0, (float)GetScreenHeight() / 2 - angleX * 10, GetScreenWidth(), GetScreenHeight() + angleX * 10, DARKGREEN);
        invDet = 1.0f / (planeX * dirY - dirX * planeY);
        transformX = invDet * (dirY * rpx - dirX * rpy);
        transformY = invDet * (-planeY * rpx + planeX * rpy);

        DrawCircle(GetScreenWidth() / 2.0f - angle * 10, (GetScreenHeight() / 2.0f - 1200.0f) - angleX * 10.0f, sunSize, YELLOW);
        DrawCircle(GetScreenWidth() / 2.0f - (angle - 360) * 10, (GetScreenHeight() / 2.0f - 1200.0f) - angleX * 10.0f, sunSize, YELLOW);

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
            drawEnd = lineHeight / 2 + GetScreenHeight() / 2;

            switch(map[mapX][mapY]) {
                case 1: color = { 0, 200, 0, 255 }; break;
                case 2: color = { 0, 0, 200, 255 }; break;
                case 4: color = { 200, 0, 0, 255 }; break;
                case 5: color = { 200, 200, 200, 255 }; break;
                case 6: color = { 100, 200, 255, 255 }; break;
                default: color = { 200, 0, 200, 255 }; break;
            }

            if(side == 1) { color.r /= 1.5; color.g /= 1.5; color.b /= 1.5; }
            zBuffer[x] = dist;

            drawStart -= angleX * 10;
            drawEnd -= angleX * 10;

            DrawRectangle(x, drawStart, 1, drawEnd - drawStart, color);
        }

        if(transformY > 0) {
            screenX = (int)(GetScreenWidth() / 2.0f * (1.0f + transformX / transformY));
            float scale = (GetScreenHeight() / transformY) / doxt.height / fovScale;

            float swidth = (float)doxt.width;
            float sheight = (float)doxt.height;

            int sdrawStartX = (float)screenX - doxt.width * scale / 2.0f;
            int sdrawEndX = (float)screenX + doxt.width * scale / 2.0f;
            int sdrawStartY = (float)GetScreenHeight() / 2.0f - doxt.height * scale / 2.0f - angleX * 10.0f;

            for(int s = sdrawStartX; s < sdrawEndX; ++s) {
                if(s >= 0 && s < GetScreenWidth() && transformY < zBuffer[s]) {
                    int texX = (int)((s - sdrawStartX) / scale);
                    DrawTexturePro(doxt, { (float)texX, 0, 1, (float)doxt.height }, { (float)s, (float)sdrawStartY, 1, (float)doxt.height * scale }, { 0, 0 }, 0, sPlayer.color);
                }
            }
        }

        sunSize = 100 / (fovScale * 3);
        sunSize = std::clamp(sunSize, 60.0f, 400.0f);

        DrawText(std::to_string(angle).c_str(), 15, 15, 24, GRAY);
        DrawFPS(15, 45);
        EndDrawing();
    }

    if(net_host) {
        enet_host_destroy(net_host);
        enet_deinitialize();
    }
    return 0;
}
