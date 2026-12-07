# Sparse Image Data Representation System

A console-based C program that stores an image efficiently using a **sparse matrix**.
Only the non-zero pixels are stored, as (row, column, value) triplets, instead of the whole 2D grid.

## Why this project

In many images (line drawings, scanned text, masks, QR-style patterns) most pixels are empty (value 0).
A normal 2D array wastes memory on all those zeros. A sparse matrix keeps only the pixels that matter.

Example: a 12 x 12 X-shape has 144 pixels but only 24 are non-zero.
The array needs 576 bytes, the sparse form needs 300 bytes, a saving of about 48%.

## Data structures and concepts used

| Concept | Where it is used |
|---|---|
| Array (2D) | The full image grid built for display and input (showImage, enterImage) |
| Array (1D, dynamic) | The list of triplets, Term *data, created with malloc and grown with realloc |
| Sparse matrix (triplet form) | The Sparse structure: rows, cols, count and the triplet array |
| Binary search | search() finds a pixel in O(log n), because the triplets are kept sorted |
| Shifting | setPixel() shifts elements right to insert and left to delete |

## Features

1. Enter a full image as a 2D array (converted to sparse form automatically)
2. Load a sample image (12 x 12 X-shape)
3. Set or erase a pixel (insert, update, delete)
4. Get a pixel value
5. Display the image (# = pixel, . = empty)
7. Display the sparse table (triplets with a header row)
8. Memory statistics (sparsity and memory saved)



## Sample session


===== SPARSE IMAGE SYSTEM =====
1.Enter image (2D array)  2.Load sample  3.Set/erase pixel
4.Get pixel  5.Display image  6.Display sparse table
7.Memory statistics  0.Exit
Choice: 2

Image 12 x 12
#..........#
.#........#.
..#......#..
...#....#...
....#..#....
.....##.....
.....##.....
....#..#....
...#....#...
..#......#..
.#........#.
#..........#

Choice: 7
Pixels: 144  Non-zero: 24  Sparsity: 83.3%
Array memory: 576 bytes   Sparse memory: 300 bytes
Saved: 47.9%


Sparse table (option 6, first rows):


Row Col Val
 12  12  24  <- header: rows, cols, count
  0   0 200
  0  11 255
  1   1 200
  1  10 255


## How it works

- The image is stored as a sorted array of triplets: sorted by row first, then by column.
- To read a pixel, binary search finds (row, col) in O(log n). If it is not found, the pixel is 0.
- To set a pixel: if it exists and the new value is 0, it is deleted (later elements shift left).
  If it exists, its value is updated. If it does not exist and the value is non-zero, it is inserted
  at the correct sorted position (later elements shift right).
- To display the image, a temporary 2D array is filled from the triplets and printed.

## Complexity (n = number of non-zero pixels)

| Operation | Time |
|---|---|
| Get pixel | O(log n) |
| Update existing pixel | O(log n) |
| Insert / delete pixel | O(n) (shifting) |
| Display image | O(rows x cols) |
| Space | O(n), against O(rows x cols) for a plain array |

## Limitations

- Maximum image size is 40 x 40; pixel values are 0 to 255.
- Sparse storage saves memory only when the image is sparse. Each stored pixel costs 3 numbers,
  so it helps only when fewer than about one third of the pixels are non-zero.
  The statistics option tells you when the image is too dense.
- Insert and delete are O(n) because of shifting.

## Files

- sparse_image_final.c: the complete source code (about 130 lines)
- README.md: this file

## AUTHOR
------
Hardik Kumar Jain
