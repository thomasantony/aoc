#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

const size_t MAXINPUTSIZE = 65536;
#define MAXGRIDSIZE 255

typedef struct {
  char *data;
  size_t len;
} Str_t;

typedef struct {
  int data[MAXGRIDSIZE][MAXGRIDSIZE];
  size_t ncols;
  size_t nrows;
} Grid_t;

static int read_file(const char *filename, Str_t *output) {
  static char FILEBUF[65536] = {0};

  FILE *fp = fopen(filename, "r");
  // Always check for NULL
  if (fp == NULL) {
    perror("Error opening file");
    return -1;
  }

  size_t bytes_read = fread(FILEBUF, 1, MAXINPUTSIZE, fp);
  FILEBUF[bytes_read] = '\0';
  if (bytes_read <= 0) {
    perror("Error reading file");
    return -1;
  }

  // Close the stream to flush buffers and free resources
  fclose(fp);

  *output = (Str_t){
      .data = FILEBUF,
      .len = bytes_read,
  };
  return 0;
}

static Grid_t *read_grid(const Str_t *input, Grid_t *output) {
  if (output == NULL) {
    fprintf(stderr, "output pointer cannot be NULL");
    return NULL;
  }
  size_t row = 0;
  size_t col = 0;

  char *ptr = input->data;
  size_t processed = 0;

  // Loop over each character and add to grid
  while (processed < input->len) {
    if ((col > MAXGRIDSIZE - 1) || (row > MAXGRIDSIZE - 1)) {
      fprintf(stderr, "grid size exceeded limits");
      return NULL;
    }

    char ch = *ptr++;
    if (!ch)
      break;
    if (ch == '.') {
      output->data[row][col++] = 0;
    } else if (ch == '#') {
      output->data[row][col++] = 1;
    } else if (ch == '\n' && col > 0) {
      row++;
      output->ncols = col;
      col = 0;
      continue;
    } else {
      fprintf(stderr, "Unexpected input char: %d\n", ch);
      return NULL;
    }
  }
  output->nrows = row;
  return output;
}

// For each KxK window of the grid (stride 1, no padding), output[row][col] is
// the AND of the four corner cells of the window whose top-left is (row, col).
// Output is (nrows-K+1) x (ncols-K+1).

// For each KxK window of the grid (stride 1, no padding), output[row][col] is
// the AND of the four corner cells of the window whose top-left is (row, col).
// Output is (nrows-K+1) x (ncols-K+1).
static Grid_t *bool_rotated_corner_square_convolve(const Grid_t *grid, size_t k,
                                                   size_t rotated_by_px,
                                                   Grid_t *output) {
  if (output == NULL) {
    fprintf(stderr, "output pointer cannot be NULL\n");
    return NULL;
  }
  if (k == 0 || k > grid->nrows || k > grid->ncols) {
    fprintf(stderr, "invalid kernel size %zu for %zu x %zu grid\n", k,
            grid->nrows, grid->ncols);
    return NULL;
  }

  const size_t last = k - 1; // offset from the top-left to the opposite corner
  const size_t out_rows = grid->nrows - last;
  const size_t out_cols = grid->ncols - last;

  if (rotated_by_px > last) {
    fprintf(stderr, "rotation count cannot exceed %zu for squares of size %zu",
            k - 2, k);
    return NULL;
  }

  for (size_t row = 0; row < out_rows; row++) {
    for (size_t col = 0; col < out_cols; col++) {
      if ((col + rotated_by_px > grid->ncols) ||
          (row + rotated_by_px > grid->nrows)) {
        continue;
      }

      output->data[row][col] =
          grid->data[row][col + rotated_by_px]          // top-left shifts right
          & grid->data[row + rotated_by_px][col + last] // top-right shifts down
          & grid->data[row - rotated_by_px + last][col] // bottom-left shifts up
          & grid->data[row + last]
                      [col - rotated_by_px + last]; // bottom-right shifts left
    }
  }
  output->nrows = out_rows;
  output->ncols = out_cols;
  return output;
}

static Grid_t *bool_corner_square_convolve(const Grid_t *grid, size_t k,
                                           Grid_t *output) {
  return bool_rotated_corner_square_convolve(grid, k, 0, output);
}
