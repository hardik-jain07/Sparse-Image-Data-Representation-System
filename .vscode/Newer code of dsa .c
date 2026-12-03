/* Sparse Image Data Representation System (C, console based)
 * DSA: Array, Sparse Matrix (triplet form), Binary Search, Shifting.
 * Only non-zero pixels are stored as (row, col, value). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 40                          /* max image rows / cols */

typedef struct { int row, col, val; } Term;

typedef struct {
    int rows, cols, count, cap;
    Term *data;                         /* triplets, row-major order */
} Sparse;

int readInt(const char *msg, int lo, int hi)
{
    int x;
    char buf[64];
    for (;;) {
        printf("%s", msg);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        if (sscanf(buf, "%d", &x) == 1 && x >= lo && x <= hi) return x;
        printf("  Enter a number from %d to %d\n", lo, hi);
    }
}

void create(Sparse *s, int rows, int cols)
{
    s->rows = rows; s->cols = cols; s->count = 0; s->cap = 16;
    s->data = (Term *)malloc(s->cap * sizeof(Term));
}

/* find position of (r,c) in sorted list; *found = 1 if present */
int search(Sparse *s, int r, int c, int *found)
{
    int lo = 0, hi = s->count - 1; *found = 0;
    while (lo <= hi) {                                  /* binary search */
        int mid = (lo + hi) / 2;
        Term t = s->data[mid];
        if (t.row == r && t.col == c) { *found = 1; return mid; }
        if (t.row < r || (t.row == r && t.col < c)) lo = mid + 1;
        else hi = mid - 1;
    }
    return lo;                                          /* insert position */
}

/* insert / update / delete a pixel (value 0 erases it) */
void setPixel(Sparse *s, int r, int c, int v)
{
    int found, pos = search(s, r, c, &found);
    if (found && v == 0) {                              /* delete: shift left */
        for (int k = pos; k < s->count - 1; k++) s->data[k] = s->data[k + 1];
        s->count--;
    } else if (found) {                                 /* update */
        s->data[pos].val = v;
    } else if (v != 0) {                                /* insert: shift right */
        if (s->count == s->cap) {
            s->cap *= 2;
            s->data = (Term *)realloc(s->data, s->cap * sizeof(Term));
        }
        for (int k = s->count; k > pos; k--) s->data[k] = s->data[k - 1];
        s->data[pos].row = r; s->data[pos].col = c; s->data[pos].val = v;
        s->count++;
    }
}
int getPixel(Sparse *s, int r, int c)
{
    int found, pos = search(s, r, c, &found);
    return found ? s->data[pos].val : 0;
}
void showImage(Sparse *s)
{
    int img[MAX][MAX] = {{0}};
    for (int k = 0; k < s->count; k++) img[s->data[k].row][s->data[k].col] = s->data[k].val;
    printf("\nImage %d x %d\n", s->rows, s->cols);
    for (int i = 0; i < s->rows; i++) {
        for (int j = 0; j < s->cols; j++) putchar(img[i][j] ? '#' : '.');
        putchar('\n');
    }
}
void showTable(Sparse *s)
{
    printf("\nRow Col Val\n%3d %3d %3d   <- header: rows, cols, non-zero count\n",
           s->rows, s->cols, s->count);
    for (int k = 0; k < s->count; k++)
        printf("%3d %3d %3d\n", s->data[k].row, s->data[k].col, s->data[k].val);
}
void stats(Sparse *s)
{
    int total = s->rows * s->cols;
    int dense = total * (int)sizeof(int);
    int sparse = (s->count + 1) * 3 * (int)sizeof(int);
    printf("\nPixels: %d   Non-zero: %d   Sparsity: %.1f%%\n",
           total, s->count, 100.0 * (total - s->count) / total);
    printf("Array memory: %d bytes   Sparse memory: %d bytes\n", dense, sparse);
    if (sparse < dense) printf("Saved: %.1f%%\n", 100.0 * (dense - sparse) / dense);
    else printf("Too dense: sparse form is not smaller.\n");
}
void loadSample(Sparse *s)                              /* X shape, 12 x 12 */
{
    free(s->data); create(s, 12, 12);
    for (int i = 0; i < 12; i++) { setPixel(s, i, i, 200); setPixel(s, i, 11 - i, 255); }
}
void enterImage(Sparse *s)                              /* dense array -> sparse */
{
    int r = readInt("Rows: ", 1, MAX), c = readInt("Cols: ", 1, MAX);
    free(s->data); create(s, r, c);
    printf("Enter pixel values (0-255), row by row:\n");
    for (int i = 0; i < r; i++)
        for (int j = 0; j < c; j++) {
            char buf[32]; int v = 0;
            if (scanf("%31s", buf) == 1) v = atoi(buf);
            if (v > 255) v = 255;
            if (v > 0) setPixel(s, i, j, v);
        }
    while (getchar() != '\n') {}
}

int main(void)
{
    Sparse img;
    int ch, r, c;
    create(&img, 10, 10);
    do {
        printf("\n===== SPARSE IMAGE SYSTEM =====\n"
               "1.Blank image  2.Enter image (2D array)  3.Load sample\n"
               "4.Set/erase pixel  5.Get pixel  6.Display image\n"
               "7.Display sparse table  8.Memory statistics  0.Exit\n");
        ch = readInt("Choice: ", 0, 8);
        if (ch == 1) {
            r = readInt("Rows: ", 1, MAX); c = readInt("Cols: ", 1, MAX);
            free(img.data); create(&img, r, c);
        } else if (ch == 2) { enterImage(&img); showImage(&img); }
        else if (ch == 3) { loadSample(&img); showImage(&img); }
        else if (ch == 4 || ch == 5) {
            r = readInt("Row: ", 0, img.rows - 1);
            c = readInt("Col: ", 0, img.cols - 1);
            if (ch == 4) setPixel(&img, r, c, readInt("Value (0 erases): ", 0, 255));
            else printf("Pixel (%d,%d) = %d\n", r, c, getPixel(&img, r, c));
        }
        else if (ch == 6) showImage(&img);
        else if (ch == 7) showTable(&img);
        else if (ch == 8) stats(&img);
    } while (ch != 0);
    free(img.data);
    return 0;
}