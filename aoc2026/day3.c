#include "aoc.h"
#include <assert.h>
#include <string.h>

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
// Count all rotated versions of squares whose four corners are all '#'
static size_t count_rotated_squares(const Grid_t *grid) {
  static Grid_t out; // large, so keep it off the stack
  size_t total = 0;
  size_t max_k = grid->nrows < grid->ncols ? grid->nrows : grid->ncols;
  for (size_t k = 2; k <= max_k; k++) {
    memset(&out, 0, sizeof out);
    for (size_t rot = 0; rot < k - 1; rot++) {
      bool_rotated_corner_square_convolve(grid, k, rot, &out);
      for (size_t r = 0; r < out.nrows; r++)
        for (size_t c = 0; c < out.ncols; c++) {
          total += out.data[r][c];
        }
    }
  }
  return total;
}

// Count axis-aligned squares whose four corners are all '#', over every side
// length.
//
// A window of size K (K x K cells) has side length K-1, so K starts at 2.
static size_t count_squares(const Grid_t *grid) {
  static Grid_t out; // large, so keep it off the stack
  size_t total = 0;
  size_t max_k = grid->nrows < grid->ncols ? grid->nrows : grid->ncols;
  for (size_t k = 2; k <= max_k; k++) {
    memset(&out, 0, sizeof out);
    bool_corner_square_convolve(grid, k, &out);
    for (size_t r = 0; r < out.nrows; r++)
      for (size_t c = 0; c < out.ncols; c++)
        total += out.data[r][c];
  }
  return total;
}

// `map` is rows separated by '\n', with a trailing '\n' (read_grid needs it).
static size_t part1_solution(const char *map) {
  static Grid_t grid;
  memset(&grid, 0, sizeof grid);
  Str_t s = {.data = (char *)map, .len = strlen(map)};
  Grid_t *g = read_grid(&s, &grid);
  assert(g != NULL);
  return count_squares(g);
}

// `map` is rows separated by '\n', with a trailing '\n' (read_grid needs it).
static size_t part2_solution(const char *map) {
  static Grid_t grid;
  memset(&grid, 0, sizeof grid);
  Str_t s = {.data = (char *)map, .len = strlen(map)};
  Grid_t *g = read_grid(&s, &grid);
  assert(g != NULL);
  return count_rotated_squares(g);
}

static void run_tests(void) {
  // Part 1 tests
  // Each of these maps contains one square
  assert(part1_solution("#...#\n.....\n.....\n.....\n#...#\n") == 1);
  assert(part1_solution(".#..#\n.....\n.....\n.#..#\n.....\n") == 1);
  assert(part1_solution(".....\n.....\n.##..\n.##..\n.....\n") == 1);
  assert(part1_solution("#.###\n.##.#\n##.##\n.#.#.\n.##.#\n") == 1);

  // Each of these maps contains two squares
  assert(part1_solution("#..#\n.##.\n.##.\n#..#\n") == 2);
  assert(part1_solution("#...#\n.....\n..#.#\n.....\n#.#.#\n") == 2);
  assert(
      part1_solution(
          "#...#..\n.......\n..#...#\n.......\n#...#..\n.......\n..#...#\n") ==
      2);
  assert(part1_solution(".##..\n.##.#\n.....\n#.##.\n..##.\n") == 2);

  // Four small squares and one large
  assert(part1_solution("#.#.#\n.....\n#.#.#\n.....\n#.#.#\n") == 5);

  // A full 5x5 grid: 16 + 9 + 4 + 1
  assert(part1_solution("#####\n#####\n#####\n#####\n#####\n") == 30);

  // Part 2 tests (squares may be rotated)
  // Each of these maps contains one square
  assert(part2_solution("#...#\n.....\n.....\n.....\n#...#\n") == 1);
  assert(part2_solution(".#...\n....#\n.....\n#....\n...#.\n") == 1);
  assert(part2_solution("..#..\n.....\n#...#\n.....\n..#..\n") == 1);
  assert(
      part2_solution(
          "....#..\n.......\n#......\n.......\n......#\n.......\n..#....\n") ==
      1);

  // Each of these maps contains 6 squares (four small, a medium and a large)
  assert(
      part2_solution(
          "#..#..#\n.......\n.......\n#..#..#\n.......\n.......\n#..#..#\n") ==
      6);
  assert(
      part2_solution(
          "..#....\n....#..\n.#....#\n...#...\n#....#.\n..#....\n....#..\n") ==
      6);

  // This map contains 5 squares
  assert(part2_solution("#.###\n.##.#\n##.##\n.#.#.\n.##.#\n") == 5);

  // A full 7x7 grid: 1*6^2 + 2*5^2 + 3*4^2 + 4*3^2 + 5*2^2 + 6*1^2
  assert(
      part2_solution(
          "#######\n#######\n#######\n#######\n#######\n#######\n#######\n") ==
      196);

  printf("All tests passed\n");
}

int get_num_squares(const Grid_t *grid) {
  int num_squares = 0;
  for (size_t k = 2; k <= grid->ncols; k++) {
    Grid_t convolved = {0};
    bool_corner_square_convolve(grid, k, &convolved);
    for (size_t i = 0; i < grid->nrows; i++) {
      for (size_t j = 0; j < grid->ncols; j++) {
        num_squares += convolved.data[i][j];
      }
    }
  }
  return num_squares;
}

int main() {
  run_tests();

  Str_t data = {0};
  read_file("day3.txt", &data);
  int part1 = part1_solution(data.data);
  int part2 = part2_solution(data.data);

  printf("part 1 = %d\n", part1);
  printf("part 2 = %d\n", part2);

  return 0;
}
