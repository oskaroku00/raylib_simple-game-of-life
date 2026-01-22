#include "./include/raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <time.h>

typedef struct Cell {
    Color c;
    bool alive;
} Cell;

typedef struct {
    int dx; // Change in X
    int dy; // Change in Y
} offset_cardinal;
typedef struct {
    int dx; // Change in X
    int dy; // Change in Y
} pair;

typedef struct Grid {
    int size;
    // If I use only one pointer the memory is continued and is easyer to copy to other variables
    Cell **arr; // 2D array pointer defined at compile time
} Grid;
Grid create_grid(int h);
void INIT_DrawGrid(Grid *g, int CELL_SIZE);
Vector2 get_mouse_position_grid();
void Mouse_Zoom_Drag(Camera2D *camera);
void populate_random(Grid *g);
int rand_int_range(int lower_bound, int upper_bound);

int main(void)
{
    srand((unsigned int)time(NULL));
    int WINDOW_WIDTH = 1024;
    int WINDOW_HEIGHT = 512;
    int DESIRED_FPS = 60;
    // window creation
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "game-of-life");

    const int GRID_SIZE = 64;
    const int grid_size = 20;

    Camera2D camera = {0};
    camera.zoom = 1.0f;

    SetTargetFPS(DESIRED_FPS);
    Grid g = create_grid(GRID_SIZE);

    // Contador de ciclos y frames
    int frames = 0;
    int generations = 0;
    int interval = 10;
    int interval_count = 0;
    bool pause = true;
    //
    // Main gameloop
    while (!WindowShouldClose()) // Detect window close button or ESC key
    {
        // Camera 2d movement and zoom
        Mouse_Zoom_Drag(&camera);

        ClearBackground(RAYWHITE);
        if (IsKeyPressed(KEY_UP)) {
            interval++;
        }
        if (IsKeyPressed(KEY_DOWN)) {
            interval--;
        }
        if (IsKeyPressed(KEY_P)) {
            pause = !pause;
        }
        // Draw
        BeginDrawing();

        // Start camera and all scene drawing
        BeginMode2D(camera);

        // Draw the squares of life and death
        INIT_DrawGrid(&g, GRID_SIZE);

        //.Mouse related stuff && painting lives
        Vector2 worldPos = GetScreenToWorld2D(GetMousePosition(), camera);
        int cellX = (int)(worldPos.x / GRID_SIZE);
        int cellY = (int)(worldPos.y / GRID_SIZE);
        if (cellX >= 0 && cellX < GRID_SIZE && cellY >= 0 && cellY < GRID_SIZE) {
            DrawRectangleLines(cellX * GRID_SIZE, cellY * GRID_SIZE, GRID_SIZE, GRID_SIZE, RED);

            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                g.arr[cellX][cellY].alive = !g.arr[cellX][cellY].alive;
            }
        }
        DrawTextEx(GetFontDefault(), TextFormat("[%i, %i]", cellX, cellY),
                   Vector2Multiply(worldPos, (Vector2){1.1, 1.1}), 20, 2, BLACK);

        // game rules and generatios passing
        // next generation prepare
        // this will flip the state of the cell at the end
        int total_elements = g.size * g.size;
        pair *change_arr = malloc(total_elements * sizeof(pair));

        int placer = 0;
        interval_count++;
        if (!pause && interval_count >= interval) {
            interval_count = 0;

            for (int x = 0; x < g.size; x++) {
                for (int y = 0; y < g.size; y++) {
                    int alive_neighbours = 0;

                    // Define the 8 directions: Top-Left, Top, Top-Right, Left, Right, Bottom-Left, Bottom, Bottom-Right
                    const offset_cardinal NEIGHBORS[8] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0},
                                                          {1, 0},   {-1, 1}, {0, 1},  {1, 1}};
                    // Count alive cells around
                    for (int l = 0; l < 8; l++) {
                        // the offset needs to be between boundaries
                        if (g.arr[(x + NEIGHBORS[l].dx + g.size) % g.size][(y + NEIGHBORS[l].dy + g.size) % g.size]
                                .alive) {
                            alive_neighbours++;
                        }
                    }
                    // if (g.arr[x][y].alive && alive_neighbours == 2 || alive_neighbours == 3) {
                    //     change_arr[placer] = (pair){x, y};
                    //     placer++;
                    // } else if (!g.arr[x][y].alive && alive_neighbours == 3) {
                    //     change_arr[placer] = (pair){x, y};
                    //     placer++;
                    // }
                    bool currently_alive = g.arr[x][y].alive;
                    bool should_be_alive = false;

                    if (currently_alive) {
                        if (alive_neighbours == 2 || alive_neighbours == 3) {
                            should_be_alive = true;
                        }
                    } else {
                        if (alive_neighbours == 3) {
                            should_be_alive = true;
                        }
                    }

                    // Only record if the state is actually changing
                    if (currently_alive != should_be_alive) {
                        change_arr[placer++] = (pair){x, y};
                    }
                }
            }
            for (int i = 0; i < placer; i++) {
                g.arr[change_arr[i].dx][change_arr[i].dy].alive = !g.arr[change_arr[i].dx][change_arr[i].dy].alive;
            }
            generations++;
        }
        if (IsKeyPressed(KEY_R)) {
            populate_random(&g);
        }

        frames++;
        EndMode2D();

        // Help text FPS + other info
        // Topscrean over the 2D map
        const char *gen_text = 0;
        const char *pause_text = 0;
        if (pause) {
            pause_text = "paused";
        } else {
            pause_text = "running";
        }
        gen_text = TextFormat("Generation: %i (state: %s)", generations, pause_text);
        DrawText(gen_text, 10, 10, 20, DARKGRAY);
        DrawText(TextFormat("Generation Interval in FPS: %i", interval), 10, 44, 20, DARKGRAY);
        EndDrawing();
    }
    // No pinso liberar la memoria de la greed, que se pudra en la ram me da pereza hacer un bucle de free

    // destroy the window and cleanup the OpenGL context
    CloseWindow();
    return 0;
}
void Mouse_Zoom_Drag(Camera2D *camera)
{
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 delta = GetMouseDelta();
        delta = Vector2Scale(delta, -1.0f / camera->zoom);
        camera->target = Vector2Add(camera->target, delta);
    }
    float wheel = GetMouseWheelMove();
    if (wheel != 0) {
        // Get the world point that is under the mouse
        Vector2 mouseWorldPos = GetScreenToWorld2D(GetMousePosition(), *camera);

        // Set the offset to where the mouse is
        camera->offset = GetMousePosition();

        // Set the target to match, so that the camera maps the world space
        // point under the cursor to the screen space point under the cursor
        // at any zoom
        camera->target = mouseWorldPos;

        // Zoom increment
        // Uses log scaling to provide consistent zoom speed
        float scale = 0.2f * wheel;
        camera->zoom = Clamp(expf(logf(camera->zoom) + scale), 0.125f, 64.0f);
    }
}

Grid create_grid(int h)

{
    Grid g;
    g.size = h;
    // Magic pointe aritmetic
    // alloc the initial arr[h]
    g.arr = (Cell **)malloc(h * sizeof(Cell *));

    for (int i = 0; i < h; i++) {
        // Now I alloc every arr[i][h]
        g.arr[i] = (Cell *)malloc(h * sizeof(Cell));
        for (int j = 0; j < h; j++) {
            g.arr[i][j].c = GRAY;
            g.arr[i][j].alive = false;
        }
    }

    return g;
}
void INIT_DrawGrid(Grid *g, int CELL_SIZE)
{
    Color ALIVE = GREEN;
    Color DEAD = GRAY;

    for (int x = 0; x < g->size; x++) {
        for (int y = 0; y < g->size; y++) {
            int posX = x * CELL_SIZE;
            int posY = y * CELL_SIZE;

            if (g->arr[x][y].alive) {
                // if (g->arr[x][y].c )
                DrawRectangle(posX, posY, CELL_SIZE, CELL_SIZE, ALIVE);
            } else {

                DrawRectangle(posX, posY, CELL_SIZE, CELL_SIZE, DEAD);
            }

            DrawRectangleLines(posX, posY, CELL_SIZE, CELL_SIZE, BLACK);
        }
    }
}

void populate_random(Grid *g)
{

    Color DEAD = GRAY;
    int size = g->size;
    Color R_ALIVE = (Color){rand_int_range(0, 256), rand_int_range(0, 256), rand_int_range(0, 256), 1};

    for (int x = 0; x < g->size; x++) {
        for (int y = 0; y < g->size; y++) {
            int posX = x * size;
            int posY = y * size;

            if (rand_int_range(0, 1)) {
                DrawRectangle(posX, posY, size, size, R_ALIVE);
                g->arr[x][y].alive = true;
            } else {
                g->arr[x][y].alive = false;
                DrawRectangle(posX, posY, size, size, DEAD);
            }

            DrawRectangleLines(posX, posY, size, size, BLACK);
        }
    }
}
int rand_int_range(int lower_bound, int upper_bound)
{
    return ((rand() % ( upper_bound  - lower_bound + 1)) + lower_bound);
}
