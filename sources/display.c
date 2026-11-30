#include <math.h>

// #define RAYMATH_IMPLEMENTATION
// #include "raymath.h"

#include "display.h"

#define NOTE_PADDING 10

#define BOX_NOTE_WIDTH 90
#define BOX_WIDTH 20
#define BOX_HEIGHT 100


void drawNoteBox(const char *note, const int x, const int y, const Color color)
{
    const Vector2 text_size = MeasureTextEx(GetFontDefault(), note, 20, 1);
    DrawRectangle(x, y - (text_size.y + 2 * NOTE_PADDING) / 2, BOX_NOTE_WIDTH + 2 * NOTE_PADDING, text_size.y + 2 * NOTE_PADDING, color);
    DrawRectangleLines(x, y - (text_size.y + 2 * NOTE_PADDING) / 2, BOX_NOTE_WIDTH + 2 * NOTE_PADDING, text_size.y + 2 * NOTE_PADDING, BLACK);
    DrawText(note, x + NOTE_PADDING, y - (text_size.y + 2 * NOTE_PADDING) / 2 + NOTE_PADDING, 20, BLACK);
}


// void drawLines(const CircBuffer *points, int y, Color c, float rangeMin, float rangeMax)
// {
//     float x = SCREEN_PAD;
//     float dx = (SCREEN_WIDTH - 2 * SCREEN_PAD) / (float)FREQ_HIST_LEN;
//     int p = MAP(points->buff[points->head], rangeMin, rangeMax, 50, -50); // The out range is reversed because in the screen the y grows down
//     size_t size = CircBufferSize(points);
//     for (size_t i = 0; i < size; i++)
//     {
//         int newp = MAP(CircBufferGetElement(points, i), rangeMin, rangeMax, 50, -50);
//         DrawLine(x, y + p, x + dx, y + newp, c);
//         p = newp;
//         x += dx;
//     }
// }

void drawBox(const float cent, const int x, const int y, const Color color)
{
    DrawRectangle(x, y, BOX_WIDTH, BOX_HEIGHT, color);
    DrawRectangleLines(x, y, BOX_WIDTH, BOX_HEIGHT, BLACK);

    int yLine = Remap(cent, -100, 100, y, y + BOX_HEIGHT);
    yLine = Clamp(yLine, y, y + BOX_HEIGHT);
    Vector2 pos1 = {x - 5, yLine};
    Vector2 pos2 = {x + BOX_WIDTH + 5, yLine};
    DrawLineEx(pos1, pos2, 5, RED);
}


void displayFreq(const int x, const int y, const float cent, const char *text)
{
    Color color = ColorLerp(DARKGREEN, RED, fabsf(cent) / 100.f);
    drawBox(cent, x - 50, y, color);
    drawNoteBox(text, x, y + BOX_HEIGHT / 2, color);
}