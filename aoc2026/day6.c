#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

// Support up to four connections per node
#define MAX_CONN 4
#define MAX_NODES 10000

typedef struct
{
    int val;
    int conn[MAX_CONN];
    size_t num_conn;
    int dist_from_corner;
    int x;
    int y;
} Node;

typedef struct
{
    Node nodes[MAX_NODES];
    size_t valid_indices[MAX_NODES];
    size_t num_nodes;
} Grid;

int parse_line(const char* line, Node* node)
{
    char conn_s[256];
    if (sscanf(line, "%d-%255[,0123456789]", &node->val, conn_s) != 2) {
        fprintf(stderr, "Unexpected input in file: %s\n", line);
        return -1;
    }
    char *ptr = conn_s;
    char *end_ptr = NULL;
    while (node->num_conn < MAX_CONN)
    {
        // Extract one integer
        const int val = strtol(ptr, &end_ptr, 10);
        if(ptr == end_ptr)
        {
            break;
        }
        node->conn[node->num_conn++] = val;

        // Now move on to the next integer
        ptr = end_ptr;

        // Skip over the comma
        if(*ptr == ',')
        {
            ptr++;
        }
    }
    return 0;
}

bool is_val_valid(int val)
{
    return (val > 0 && val < MAX_NODES);
}

bool is_node_valid(const Node* node)
{
    return is_val_valid(node->val);
}

void print_node(const Node* node)
{
    printf("Node { val: %d, coord: (%d, %d), dist: %d, num_conn: %zu, to: [", node->val,
            node->x, node->y,
            node->dist_from_corner, node->num_conn);
    for (size_t i = 0; i < node->num_conn && i < MAX_CONN; i++)
    {
        if (i > 0)
        {
            printf(", ");
        }
        printf("%d", node->conn[i]);
    }
    printf("] }\n");
}

void print_grid(const Grid* grid)
{
    printf("Grid (%zu nodes):\n", grid->num_nodes);
    for (size_t i = 0; i < grid->num_nodes; i++)
    {
        size_t idx = grid->valid_indices[i];
        print_node(&grid->nodes[idx]);
    }
}

bool is_node_connected_to(const Node* node, const Node* target)
{
    for (size_t i = 0; i < node->num_conn; i++)
    {
        if (node->conn[i] == target->val)
        {
            return true;
        }
    }
    return false;
}

Node* get_or_create_node(Grid* grid, int val)
{
    if (!is_val_valid(val))
    {
        fprintf(stderr, "Node val out of range: %d\n", val);
        return NULL;
    }

    Node* slot = &grid->nodes[val];
    if (!is_node_valid(slot))
    {
        *slot = (Node){
            .val = val,
            .num_conn = 0,
            .dist_from_corner = -1,
        };
        grid->valid_indices[grid->num_nodes++] = (size_t)val;
    }
    return slot;
}

bool add_connection(Node* node, const Node* target)
{
    if (is_node_connected_to(node, target))
    {
        return true;
    }
    if (node->num_conn >= MAX_CONN)
    {
        fprintf(stderr, "Node %d exceeded MAX_CONN (%d)\n", node->val, MAX_CONN);
        return false;
    }
    node->conn[node->num_conn++] = target->val;
    return true;
}

bool add_edge(Grid* grid, int a_val, int b_val)
{
    Node* a = get_or_create_node(grid, a_val);
    Node* b = get_or_create_node(grid, b_val);
    if (a == NULL || b == NULL)
    {
        return false;
    }
    return add_connection(a, b) && add_connection(b, a);
}

Node* add_node(Grid* grid, const Node* node)
{
    Node* dst = get_or_create_node(grid, node->val);
    if (dst == NULL)
    {
        return NULL;
    }
    for (size_t i = 0; i < node->num_conn; i++)
    {
        if (!add_edge(grid, node->val, node->conn[i]))
        {
            return NULL;
        }
    }
    return dst;
}


// Multi-source BFS from all corner nodes (degree < 3).
// On an odd N x N grid, the unique farthest node (last enqueued) is the center.
const Node* bfs_get_middle_node(Grid* grid)
{
    static Node* queue[MAX_NODES];
    size_t head = 0, tail = 0;

    // Reset distances and seed the frontier with all corner nodes
    for (size_t i = 0; i < grid->num_nodes; i++)
    {
        Node* current_node = &grid->nodes[grid->valid_indices[i]];
        if (current_node->num_conn < 3)
        {
            current_node->dist_from_corner = 0;
            queue[tail++] = current_node;
        }
        else
        {
            current_node->dist_from_corner = -1;
        }
    }

    if (tail == 0)
    {
        return NULL;
    }

    // Expand until there are no more nodes in the frontier
    while (head < tail)
    {
        Node* current = queue[head++];
        for (size_t i = 0; i < current->num_conn; i++)
        {
            Node* next_node = &grid->nodes[current->conn[i]];
            if (!is_node_valid(next_node) || next_node->dist_from_corner != -1)
            {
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
void fill_coords(Grid* grid)
{
    static bool seen[MAX_NODES];
    static Node* row_buf[MAX_NODES];
    memset(seen, 0, sizeof(seen));

    Node* corner = NULL;
    for (size_t i = 0; i < grid->num_nodes; i++)
    {
        Node* current_node = &grid->nodes[grid->valid_indices[i]];
        if (current_node->num_conn < 3)
        {
            corner = current_node;
            break;
        }
    }
    if (corner == NULL)
    {
        fprintf(stderr, "No corner node found!\n");
        abort();
    }

    // Walk one border edge from corner to the next corner -> top row (y = 0)
    size_t row_len = 0;
    Node* cur = corner;
    while (true)
    {
        cur->x = (int)row_len;
        cur->y = 0;
        seen[cur->val] = true;
        row_buf[row_len++] = cur;

        if (cur->num_conn == 0 || (row_len > 1 && cur->num_conn == 2))
        {
            break;
        }

        Node* next = NULL;
        for (size_t i = 0; i < cur->num_conn; i++)
        {
            Node* cand = &grid->nodes[cur->conn[i]];
            if (!seen[cand->val] && cand->num_conn <= 3)
            {
                next = cand;
                break;
            }
        }
        assert(next != NULL);
        cur = next;
    }

    // Sweep downward row by row: each node's only unseen neighbor is (x, y + 1)
    while (row_len > 0)
    {
        size_t next_len = 0;
        for (size_t i = 0; i < row_len; i++)
        {
            Node* node = row_buf[i];
            Node* below = NULL;
            for (size_t j = 0; j < node->num_conn; j++)
            {
                Node* cand = &grid->nodes[node->conn[j]];
                if (!seen[cand->val])
                {
                    below = cand;
                    break;
                }
            }
            if (below == NULL)
            {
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

int main(void)
{
    static Grid grid;
    char line[256];

    const char* example_lines[] = {
        "7-8",
        "6-9,8",
        "1-4,6",
        "5-7,6,2",
        "9-2,4",
        "3-1",
        "8-3",
    };
    const size_t num_example_lines = sizeof(example_lines) / sizeof(example_lines[0]);
    for (size_t i = 0; i < num_example_lines; i++)
    {
        Node node = {0};
        if (parse_line(example_lines[i], &node) != 0)
        {
            return 1;
        }
        if (add_node(&grid, &node) == NULL)
        {
            return 1;
        }
    }

    const Node* middle = bfs_get_middle_node(&grid);
    assert(middle->val == 6);
    fill_coords(&grid);
    print_grid(&grid);

    memset(&grid, 0, sizeof(grid));

    FILE* fp = fopen("day6.txt", "r");
    if (fp == NULL)
    {
        perror("Failed to open day6.txt");
        return 1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (line[0] == '\n' || line[0] == '\0')
        {
            continue;
        }
        Node node = {0};
        if (parse_line(line, &node) != 0 || add_node(&grid, &node) == NULL)
        {
            fclose(fp);
            return 1;
        }
    }
    const Node* part1_sol = bfs_get_middle_node(&grid);
    printf("Part 1: %d\n", part1_sol->val);


    fclose(fp);
    return 0;
}
