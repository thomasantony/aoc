#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Support up to four connections per node
#define MAX_CONN 4
#define MAX_NODES 10000

typedef struct {
  int val;
  int conn[MAX_CONN];
  size_t num_conn;
  int dist_from_corner;
  int x;
  int y;
} Node;

typedef struct {
  Node nodes[MAX_NODES];
  size_t valid_indices[MAX_NODES];
  size_t num_nodes;
} Grid;

int parse_line(const char *line, Node *node) {
  char conn_s[256];
  if (sscanf(line, "%d-%255[,0123456789]", &node->val, conn_s) != 2) {
    fprintf(stderr, "Unexpected input in file: %s\n", line);
    return -1;
  }
  char *ptr = conn_s;
  char *end_ptr = NULL;
  while (node->num_conn < MAX_CONN) {
    // Extract one integer
    const int val = strtol(ptr, &end_ptr, 10);
    if (ptr == end_ptr) {
      break;
    }
    node->conn[node->num_conn++] = val;

    // Now move on to the next integer
    ptr = end_ptr;

    // Skip over the comma
    if (*ptr == ',') {
      ptr++;
    }
  }
  return 0;
}

bool is_val_valid(int val) { return (val > 0 && val < MAX_NODES); }

bool is_node_valid(const Node *node) { return is_val_valid(node->val); }

void print_node(const Node *node) {
  printf("Node { val: %d, coord: (%d, %d), dist: %d, num_conn: %zu, to: [",
         node->val, node->x, node->y, node->dist_from_corner, node->num_conn);
  for (size_t i = 0; i < node->num_conn && i < MAX_CONN; i++) {
    if (i > 0) {
      printf(", ");
    }
    printf("%d", node->conn[i]);
  }
  printf("] }\n");
}

void print_grid(const Grid *grid) {
  printf("Grid (%zu nodes):\n", grid->num_nodes);
  for (size_t i = 0; i < grid->num_nodes; i++) {
    size_t idx = grid->valid_indices[i];
    print_node(&grid->nodes[idx]);
  }
}

bool is_node_connected_to(const Node *node, const Node *target) {
  for (size_t i = 0; i < node->num_conn; i++) {
    if (node->conn[i] == target->val) {
      return true;
    }
  }
  return false;
}

Node *get_or_create_node(Grid *grid, int val) {
  if (!is_val_valid(val)) {
    fprintf(stderr, "Node val out of range: %d\n", val);
    return NULL;
  }

  Node *slot = &grid->nodes[val];
  if (!is_node_valid(slot)) {
    *slot = (Node){
        .val = val,
        .num_conn = 0,
        .dist_from_corner = -1,
    };
    grid->valid_indices[grid->num_nodes++] = (size_t)val;
  }
  return slot;
}

bool add_connection(Node *node, const Node *target) {
  if (is_node_connected_to(node, target)) {
    return true;
  }
  if (node->num_conn >= MAX_CONN) {
    fprintf(stderr, "Node %d exceeded MAX_CONN (%d)\n", node->val, MAX_CONN);
    return false;
  }
  node->conn[node->num_conn++] = target->val;
  return true;
}

bool add_edge(Grid *grid, int a_val, int b_val) {
  Node *a = get_or_create_node(grid, a_val);
  Node *b = get_or_create_node(grid, b_val);
  if (a == NULL || b == NULL) {
    return false;
  }
  return add_connection(a, b) && add_connection(b, a);
}

Node *add_node(Grid *grid, const Node *node) {
  Node *dst = get_or_create_node(grid, node->val);
  if (dst == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < node->num_conn; i++) {
    if (!add_edge(grid, node->val, node->conn[i])) {
      return NULL;
    }
  }
  return dst;
}

// Multi-source BFS from all corner nodes (degree < 3).
// On an odd N x N grid, the unique farthest node (last enqueued) is the center.
const Node *bfs_get_middle_node(Grid *grid) {
  static Node *queue[MAX_NODES];
  size_t head = 0, tail = 0;

  // Reset distances and seed the frontier with all corner nodes
  for (size_t i = 0; i < grid->num_nodes; i++) {
    Node *current_node = &grid->nodes[grid->valid_indices[i]];
    if (current_node->num_conn < 3) {
      current_node->dist_from_corner = 0;
      queue[tail++] = current_node;
    } else {
      current_node->dist_from_corner = -1;
    }
  }

  if (tail == 0) {
    return NULL;
  }

  // Expand until there are no more nodes in the frontier
  while (head < tail) {
    Node *current = queue[head++];
    for (size_t i = 0; i < current->num_conn; i++) {
      Node *next_node = &grid->nodes[current->conn[i]];
      if (!is_node_valid(next_node) || next_node->dist_from_corner != -1) {
        continue;
      }
      next_node->dist_from_corner = current->dist_from_corner + 1;
      queue[tail++] = next_node;
    }
  }
  return queue[tail - 1];
}

// Assign (x, y) coordinates (up to rotation/reflection) by walking one border
// edge from a corner to form the top row, then sweeping downward row by row.
void fill_coords(Grid *grid) {
  static bool seen[MAX_NODES];
  static Node *row_buf[MAX_NODES];
  memset(seen, 0, sizeof(seen));

  Node *corner = NULL;
  for (size_t i = 0; i < grid->num_nodes; i++) {
    Node *current_node = &grid->nodes[grid->valid_indices[i]];
    if (current_node->num_conn < 3) {
      corner = current_node;
      break;
    }
  }
  if (corner == NULL) {
    fprintf(stderr, "No corner node found!\n");
    abort();
  }

  // Walk one border edge from corner to the next corner -> top row (y = 0)
  size_t row_len = 0;
  Node *cur = corner;
  while (true) {
    cur->x = (int)row_len;
    cur->y = 0;
    seen[cur->val] = true;
    row_buf[row_len++] = cur;

    if (cur->num_conn == 0 || (row_len > 1 && cur->num_conn == 2)) {
      break;
    }

    Node *next = NULL;
    for (size_t i = 0; i < cur->num_conn; i++) {
      Node *cand = &grid->nodes[cur->conn[i]];
      if (!seen[cand->val] && cand->num_conn <= 3) {
        next = cand;
        break;
      }
    }
    assert(next != NULL);
    cur = next;
  }

  // Sweep downward row by row: each node's only unseen neighbor is (x, y + 1)
  while (row_len > 0) {
    size_t next_len = 0;
    for (size_t i = 0; i < row_len; i++) {
      Node *node = row_buf[i];
      Node *below = NULL;
      for (size_t j = 0; j < node->num_conn; j++) {
        Node *cand = &grid->nodes[node->conn[j]];
        if (!seen[cand->val]) {
          below = cand;
          break;
        }
      }
      if (below == NULL) {
        break;
      }
      below->x = node->x;
      below->y = node->y + 1;
      seen[below->val] = true;
      row_buf[next_len++] = below;
    }
    row_len = next_len;
  }
}

// Solves system of form a1 x  + b1 y = c1, a2x + b2y = c2 for x and y
int solve_2x2_cramer(float a1, float b1, float c1, float a2, float b2, float c2,
                     float *x, float *y) {
  // Apply Cramer's Rule
  float det = a1 * b2 - a2 * b1;
  if (fabs(det) <= 1e-4) {
    return -1;
  }
  *x = (c1 * b2 - c2 * b1) / det;
  *y = (a1 * c2 - a2 * c1) / det;
  return 0;
}

// Given
//
// (X1, Y1), (X2, Y2), (X3, Y3) - the *real* coordinates and
// (x1, y1), (x2, y2), and (x3, y3) - the assumed coordiantes
// find the real position of point `pt` - xp, yp
// This requires solving for the orientation, scale and flip
void solve_for_point(const Grid *grid, int p1, int X1, int Y1, int p2, int X2,
                     int Y2, int p3, int X3, int Y3, int p_target,
                     int *X_target, int *Y_target) {
  // P2 - P1 = (x2 - x1) u + (y2 - y1) * v
  // dX2 i + dY2 j =  dx2 * (ux i + uy j) + dy2 * (vx i + vy j)
  //
  //=> dX2 = dx2 ux + dy2 vx
  //   dY2 = dx2 uy + dy2 vy
  //
  // dX3 i + dY3 j =  dx3 * (ux i + uy j) + dy3 * (vx i + vy j)
  //=> dX3 = dx3 ux + dy3 vx
  //   dY3 = dx3 uy + dy3 vy

  int x1 = grid->nodes[p1].x;
  int x2 = grid->nodes[p2].x;
  int x3 = grid->nodes[p3].x;
  int x_target = grid->nodes[p_target].x;

  int y1 = grid->nodes[p1].y;
  int y2 = grid->nodes[p2].y;
  int y3 = grid->nodes[p3].y;
  int y_target = grid->nodes[p_target].y;

  int dx2 = (x2 - x1);
  int dy2 = (y2 - y1);
  int dx3 = (x3 - x1);
  int dy3 = (y3 - y1);

  int dX2 = X2 - X1;
  int dY2 = Y2 - Y1;
  int dX3 = X3 - X1;
  int dY3 = Y3 - Y1;

  float ux, uy, vx, vy;
  // Solve for ux, vx
  if (solve_2x2_cramer(dx2, dy2, dX2, dx3, dy3, dX3, &ux, &vx) != 0) {
    fprintf(stderr, "failed to solve for ux, vx\n");
    abort();
  }
  // Solve for uy, vy
  if (solve_2x2_cramer(dx2, dy2, dY2, dx3, dy3, dY3, &uy, &vy) != 0) {
    fprintf(stderr, "failed to solve for uy, vy\n");
    abort();
  }

  int dx_target = (x_target - x1);
  int dy_target = (y_target - y1);
  *X_target = lround(X1 + dx_target * ux + dy_target * vx);
  *Y_target = lround(Y1 + dx_target * uy + dy_target * vy);
}

int main(void) {
  static Grid grid;
  char line[256];

  const char *example_lines[] = {
      "7-8", "6-9,8", "1-4,6", "5-7,6,2", "9-2,4", "3-1", "8-3",
  };
  const size_t num_example_lines =
      sizeof(example_lines) / sizeof(example_lines[0]);
  for (size_t i = 0; i < num_example_lines; i++) {
    Node node = {0};
    if (parse_line(example_lines[i], &node) != 0) {
      return 1;
    }
    if (add_node(&grid, &node) == NULL) {
      return 1;
    }
  }

  const Node *middle = bfs_get_middle_node(&grid);
  assert(middle->val == 6);
  fill_coords(&grid);
  print_grid(&grid);

  int X, Y;
  solve_for_point(&grid, 1, 11, 20,
                         2, 10, 22,
                         3, 12, 20,
                         7, &X, &Y);
  assert(X == 12 && Y == 22);

  memset(&grid, 0, sizeof(grid));

  FILE *fp = fopen("day6.txt", "r");
  if (fp == NULL) {
    perror("Failed to open day6.txt");
    return 1;
  }

  while (fgets(line, sizeof(line), fp) != NULL) {
    if (line[0] == '\n' || line[0] == '\0') {
      continue;
    }
    Node node = {0};
    if (parse_line(line, &node) != 0 || add_node(&grid, &node) == NULL) {
      fclose(fp);
      return 1;
    }
  }
  const Node *part1_sol = bfs_get_middle_node(&grid);
  printf("Part 1: %d\n", part1_sol->val);

  fill_coords(&grid);
  solve_for_point(&grid, 1, 47, 30,
                         2, 29, 59,
                         3, 56, 35,
                         2026, &X, &Y);
  printf("Part 2: %d,%d\n", X, Y);

  fclose(fp);
  return 0;
}
