
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIM 60          /* max rows / cols so it fits a console */

/* ---------- Sparse matrix (triplet form) ---------- */
typedef struct {
    int row;
    int col;
    int val;
} Term;

typedef struct {
    int rows;               /* image height */
    int cols;               /* image width  */
    int count;              /* number of non-zero pixels */
    int cap;                /* allocated capacity of data[] */
    Term *data;             /* array of triplets, kept in row-major order */
} Sparse;

/* ---------- helpers ---------- */
static int read_int(const char *prompt, int lo, int hi)
{
    int x;
    char buf[64];
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        if (sscanf(buf, "%d", &x) == 1 && x >= lo && x <= hi) return x;
        printf("  Please enter a number between %d and %d.\n", lo, hi);
    }
}

static int cmp_terms(const void *a, const void *b)
{
    const Term *x = (const Term *)a, *y = (const Term *)b;
    if (x->row != y->row) return x->row - y->row;
    return x->col - y->col;
}

static int sp_init(Sparse *s, int rows, int cols)
{
    s->rows = rows;
    s->cols = cols;
    s->count = 0;
    s->cap = 16;
    s->data = (Term *)malloc(s->cap * sizeof(Term));
    return s->data != NULL;
}

static void sp_free(Sparse *s)
{
    free(s->data);
    s->data = NULL;
    s->count = s->cap = 0;
}

static void sp_reserve(Sparse *s, int need)
{
    if (need <= s->cap) return;
    while (s->cap < need) s->cap *= 2;
    Term *p = (Term *)realloc(s->data, s->cap * sizeof(Term));
    if (!p) { printf("Out of memory\n"); exit(1); }
    s->data = p;
}

/* ---------- Dense (2D array) <-> Sparse conversion ---------- */
static void sp_from_dense(Sparse *s, int img[MAX_DIM][MAX_DIM], int rows, int cols)
{
    sp_init(s, rows, cols);
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (img[i][j] != 0) {
                sp_reserve(s, s->count + 1);
                s->data[s->count].row = i;
                s->data[s->count].col = j;
                s->data[s->count].val = img[i][j];
                s->count++;
            }
}

static void sp_to_dense(const Sparse *s, int img[MAX_DIM][MAX_DIM])
{
    memset(img, 0, sizeof(int) * MAX_DIM * MAX_DIM);
    for (int k = 0; k < s->count; k++)
        img[s->data[k].row][s->data[k].col] = s->data[k].val;
}

/* ---------- Pixel get / set (insert, update, delete) ---------- */
static int sp_get(const Sparse *s, int r, int c)
{
    int lo = 0, hi = s->count - 1;          /* binary search: list is sorted */
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const Term *t = &s->data[mid];
        if (t->row == r && t->col == c) return t->val;
        if (t->row < r || (t->row == r && t->col < c)) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

static void sp_set(Sparse *s, int r, int c, int v)
{
    int pos = 0;
    while (pos < s->count &&
           (s->data[pos].row < r || (s->data[pos].row == r && s->data[pos].col < c)))
        pos++;

    int exists = (pos < s->count && s->data[pos].row == r && s->data[pos].col == c);

    if (exists) {
        if (v == 0) {                                  /* delete: shift left */
            for (int k = pos; k < s->count - 1; k++) s->data[k] = s->data[k + 1];
            s->count--;
        } else {
            s->data[pos].val = v;                      /* update */
        }
    } else if (v != 0) {                               /* insert: shift right */
        sp_reserve(s, s->count + 1);
        for (int k = s->count; k > pos; k--) s->data[k] = s->data[k - 1];
        s->data[pos].row = r;
        s->data[pos].col = c;
        s->data[pos].val = v;
        s->count++;
    }
}

/* ---------- Display ---------- */
static void sp_print_triplets(const Sparse *s)
{
    printf("\nTriplet (sparse) representation\n");
    printf("  %-6s %-6s %-6s\n", "Row", "Col", "Value");
    printf("  %-6d %-6d %-6d   <- header: rows, cols, non-zero count\n",
           s->rows, s->cols, s->count);
    for (int k = 0; k < s->count; k++)
        printf("  %-6d %-6d %-6d\n", s->data[k].row, s->data[k].col, s->data[k].val);
}

static void sp_print_image(const Sparse *s)
{
    static int img[MAX_DIM][MAX_DIM];
    const char *ramp = ".:-=+*#%@";            /* 9 shades for values 1..255 */
    sp_to_dense(s, img);
    printf("\nImage (%d x %d)  ['.' = empty pixel]\n", s->rows, s->cols);
    printf("     ");
    for (int j = 0; j < s->cols; j++) printf("%d", j % 10);
    printf("\n");
    for (int i = 0; i < s->rows; i++) {
        printf("%3d  ", i);
        for (int j = 0; j < s->cols; j++) {
            int v = img[i][j];
            if (v == 0) putchar(' ');
            else putchar(ramp[(v - 1) * 9 / 255]);
        }
        putchar('\n');
    }
}

/* ---------- Transpose ---------- */

/* Simple transpose: for each column of the original, scan all terms.
 * Time O(cols * count). Output comes out already in row-major order. */
static Sparse sp_transpose_simple(const Sparse *a, long *steps)
{
    Sparse b;
    sp_init(&b, a->cols, a->rows);
    sp_reserve(&b, a->count > 0 ? a->count : 1);
    b.count = a->count;
    long st = 0;
    int k = 0;
    for (int c = 0; c < a->cols; c++)
        for (int i = 0; i < a->count; i++) {
            st++;
            if (a->data[i].col == c) {
                b.data[k].row = a->data[i].col;
                b.data[k].col = a->data[i].row;
                b.data[k].val = a->data[i].val;
                k++;
            }
        }
    if (steps) *steps = st;
    return b;
}

/* Fast transpose: count terms per column, compute where each column's
 * first term goes (start positions), then place every term once.
 * Time O(cols + count). */
static Sparse sp_transpose_fast(const Sparse *a, long *steps)
{
    Sparse b;
    int *rowTerms = (int *)calloc(a->cols > 0 ? a->cols : 1, sizeof(int));
    int *startPos = (int *)calloc(a->cols > 0 ? a->cols : 1, sizeof(int));
    long st = 0;

    sp_init(&b, a->cols, a->rows);
    sp_reserve(&b, a->count > 0 ? a->count : 1);
    b.count = a->count;

    for (int i = 0; i < a->count; i++) { rowTerms[a->data[i].col]++; st++; }
    for (int c = 1; c < a->cols; c++)   { startPos[c] = startPos[c - 1] + rowTerms[c - 1]; st++; }
    for (int i = 0; i < a->count; i++) {
        int j = startPos[a->data[i].col]++;
        b.data[j].row = a->data[i].col;
        b.data[j].col = a->data[i].row;
        b.data[j].val = a->data[i].val;
        st++;
    }
    free(rowTerms);
    free(startPos);
    if (steps) *steps = st;
    return b;
}

/* ---------- Image operations built on the sparse form ---------- */

/* Rotate 90 degrees clockwise = transpose, then mirror the columns. */
static Sparse sp_rotate90(const Sparse *a)
{
    Sparse t = sp_transpose_fast(a, NULL);
    for (int k = 0; k < t.count; k++)
        t.data[k].col = t.cols - 1 - t.data[k].col;
    qsort(t.data, t.count, sizeof(Term), cmp_terms);   /* restore row-major order */
    return t;
}

static void sp_flip_horizontal(Sparse *a)
{
    for (int k = 0; k < a->count; k++)
        a->data[k].col = a->cols - 1 - a->data[k].col;
    qsort(a->data, a->count, sizeof(Term), cmp_terms);
}

static void sp_invert_positive(Sparse *a)   /* negative of existing pixels: 256 - v */
{
    for (int k = 0; k < a->count; k++)
        a->data[k].val = 256 - a->data[k].val > 255 ? 255 : 256 - a->data[k].val;
}

/* ---------- Statistics ---------- */
static void sp_stats(const Sparse *s)
{
    long total = (long)s->rows * s->cols;
    long dense_bytes  = total * (long)sizeof(int);
    long sparse_bytes = (long)(s->count + 1) * 3 * (long)sizeof(int);   /* +1 header row */
    double sparsity = total ? 100.0 * (total - s->count) / total : 0.0;

    printf("\nImage statistics\n");
    printf("  Size                : %d x %d = %ld pixels\n", s->rows, s->cols, total);
    printf("  Non-zero pixels     : %d\n", s->count);
    printf("  Zero pixels         : %ld\n", total - s->count);
    printf("  Sparsity            : %.2f %%\n", sparsity);
    printf("  Dense array memory  : %ld bytes\n", dense_bytes);
    printf("  Sparse triplet mem. : %ld bytes\n", sparse_bytes);
    if (sparse_bytes < dense_bytes)
        printf("  Saving              : %.2f %% less memory\n",
               100.0 * (dense_bytes - sparse_bytes) / dense_bytes);
    else
        printf("  Sparse form is NOT smaller here (image is too dense).\n");
}

/* ---------- Input / samples ---------- */
static void load_sample(Sparse *s, int which)
{
    static int img[MAX_DIM][MAX_DIM];
    int n = 15;
    memset(img, 0, sizeof img);
    if (which == 1) {                       /* diagonal cross (X) */
        for (int i = 0; i < n; i++) { img[i][i] = 200; img[i][n - 1 - i] = 255; }
    } else if (which == 2) {                /* hollow rectangle with a dot */
        for (int j = 2; j < 13; j++) { img[2][j] = 180; img[12][j] = 180; }
        for (int i = 2; i < 13; i++) { img[i][2] = 220; img[i][12] = 220; }
        img[7][7] = 255;
    } else {                                /* letter L shape (non-square: 12 x 8) */
        n = 12;
        for (int i = 0; i < 12; i++) img[i][1] = 255;
        for (int j = 1; j < 7; j++)  img[11][j] = 150;
    }
    int rows = (which == 3) ? 12 : 15;
    int cols = (which == 3) ? 8  : 15;
    sp_free(s);
    sp_from_dense(s, img, rows, cols);
}

static void enter_dense_image(Sparse *s)
{
    static int img[MAX_DIM][MAX_DIM];
    int rows = read_int("Rows (1-60): ", 1, MAX_DIM);
    int cols = read_int("Cols (1-60): ", 1, MAX_DIM);
    memset(img, 0, sizeof img);
    printf("Enter %d pixel values (0-255) for each of the %d rows:\n", cols, rows);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int v;
            if (scanf("%d", &v) != 1) exit(0);
            img[i][j] = (v < 0) ? 0 : (v > 255 ? 255 : v);
        }
    }
    int ch; while ((ch = getchar()) != '\n' && ch != EOF) {}
    sp_free(s);
    sp_from_dense(s, img, rows, cols);
}

static void menu(void)
{
    printf("\n========== SPARSE IMAGE SYSTEM ==========\n");
    printf(" 1. Create blank image\n");
    printf(" 2. Enter image as full 2D array (dense -> sparse)\n");
    printf(" 3. Load sample image\n");
    printf(" 4. Set / erase a pixel (insert, update, delete)\n");
    printf(" 5. Get a pixel value\n");
    printf(" 6. Display image\n");
    printf(" 7. Display sparse triplet table\n");
    printf(" 8. Transpose (simple method)\n");
    printf(" 9. Transpose (fast method)\n");
    printf("10. Compare simple vs fast transpose\n");
    printf("11. Rotate 90 degrees clockwise\n");
    printf("12. Flip horizontally\n");
    printf("13. Negative (invert pixel values)\n");
    printf("14. Memory / sparsity statistics\n");
    printf(" 0. Exit\n");
}

int main(void)
{
    Sparse img;
    sp_init(&img, 10, 10);
    int choice;

    do {
        menu();
        choice = read_int("Choice: ", 0, 14);
        switch (choice) {
        case 1: {
            int r = read_int("Rows (1-60): ", 1, MAX_DIM);
            int c = read_int("Cols (1-60): ", 1, MAX_DIM);
            sp_free(&img);
            sp_init(&img, r, c);
            printf("Blank %d x %d image created.\n", r, c);
            break;
        }
        case 2: enter_dense_image(&img); sp_print_image(&img); break;
        case 3: {
            printf("1) Cross  2) Frame with dot  3) Letter L (12x8)\n");
            load_sample(&img, read_int("Sample: ", 1, 3));
            sp_print_image(&img);
            break;
        }
        case 4: {
            int r = read_int("Row: ", 0, img.rows - 1);
            int c = read_int("Col: ", 0, img.cols - 1);
            int v = read_int("Value (0 erases, 1-255): ", 0, 255);
            sp_set(&img, r, c, v);
            printf("Pixel (%d,%d) = %d. Non-zero pixels now: %d\n", r, c, v, img.count);
            break;
        }
        case 5: {
            int r = read_int("Row: ", 0, img.rows - 1);
            int c = read_int("Col: ", 0, img.cols - 1);
            printf("Pixel (%d,%d) = %d\n", r, c, sp_get(&img, r, c));
            break;
        }
        case 6: sp_print_image(&img); break;
        case 7: sp_print_triplets(&img); break;
        case 8: case 9: {
            long steps;
            Sparse t = (choice == 8) ? sp_transpose_simple(&img, &steps)
                                     : sp_transpose_fast(&img, &steps);
            sp_free(&img);
            img = t;
            printf("Transposed using %s method (%ld basic steps).\n",
                   choice == 8 ? "simple" : "fast", steps);
            sp_print_triplets(&img);
            sp_print_image(&img);
            break;
        }
        case 10: {
            long s1, s2;
            Sparse t1 = sp_transpose_simple(&img, &s1);
            Sparse t2 = sp_transpose_fast(&img, &s2);
            int same = (t1.count == t2.count) &&
                       memcmp(t1.data, t2.data, t1.count * sizeof(Term)) == 0;
            printf("\nTerms = %d, columns = %d\n", img.count, img.cols);
            printf("  Simple : %ld steps  [O(cols x terms)]\n", s1);
            printf("  Fast   : %ld steps  [O(cols + terms)]\n", s2);
            printf("  Results identical: %s\n", same ? "YES" : "NO");
            sp_free(&t1); sp_free(&t2);
            break;
        }
        case 11: {
            Sparse t = sp_rotate90(&img);
            sp_free(&img); img = t;
            sp_print_image(&img);
            break;
        }
        case 12: sp_flip_horizontal(&img); sp_print_image(&img); break;
        case 13: sp_invert_positive(&img); sp_print_image(&img); break;
        case 14: sp_stats(&img); break;
        }
    } while (choice != 0);

    
    sp_free(&img);
    printf("Goodbye.\n");
    return 0;
}