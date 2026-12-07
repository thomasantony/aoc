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

bool is_node_valid(const Node* node)
{
    return (node->val > 0 && node->val < MAX_NODES);
}

void print_node(const Node* node)
{
    printf("Node { val: %d, dist: %d, num_conn: %zu, to: [", node->val, node->dist_from_corner, node->num_conn);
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

bool is_node_connected_to(const Node* node, int conn)
{
    for(size_t i = 0; i < node->num_conn; i++)
    {
        if(node->conn[i] == conn)
        {
            return true;
        }
    }
    return false;
}

Node* add_node(Grid* grid, const Node* node)
{
    if (is_node_valid(node) == false)
    {
        fprintf(stderr, "Node val out of range: %d\n", node->val);
        return NULL;
    }
    bool already_present = is_node_valid(&grid->nodes[node->val]);

    if (!already_present)
    {
        // Only overwrite node if it was not already present
        grid->nodes[node->val] = *node;
        grid->valid_indices[grid->num_nodes++] = (size_t)node->val;
    }else{
        // Only add the connections?
        Node* existing = &grid->nodes[node->val];
        for(size_t i = 0; i < node->num_conn; i++)
        {
            existing->conn[existing->num_conn++] = node->conn[i];
        }
    }

    grid->nodes[node->val].dist_from_corner = -1;

    // Add "backlinks" from the connected nodes if needed
    for(size_t i = 0; i < node->num_conn; i++)
    {
        Node new_node = {
            .val = node->conn[i],
            .num_conn = 0,
        };
        Node* n = add_node(grid, &new_node);
        if(is_node_connected_to(n, node->val) == false)
        {
            n->conn[n->num_conn++] = node->val;
        }
    }
    return &grid->nodes[node->val];
}


// Use a BFS iteration to update position values of all the nodes in the grid
// starting from a root node
//
// The assumption is that all the nodes are connected
int bfs_get_middle_node(Grid* grid)
{
    static Node* queue[MAX_NODES];
    size_t head = 0, tail = 0;

    // Add all corner nodes to the frontier
    for(size_t i = 0; i<grid->num_nodes; i++)
    {
        Node* current_node = &grid->nodes[grid->valid_indices[i]];
        if(current_node->num_conn < 3)
        {
            current_node->dist_from_corner = 0;
            queue[tail++] = current_node;
        }
    }

    // Expand until there is no more nodes in the frontier
    while(head < tail)
    {
        Node* current = queue[head++];
        // Update the position of all the connected nodes that have not been seen yet
        for(size_t i = 0; i < current->num_conn; i++)
        {
            Node* next_node = &grid->nodes[current->conn[i]];
            if(next_node -> dist_from_corner != -1)
            {
                continue;
            }

            if (is_node_valid(next_node))
            {
                next_node->dist_from_corner = current->dist_from_corner + 1;
                queue[tail++] = next_node;
            }
        }
    }
    return queue[tail - 1]->val;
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

    int middle = bfs_get_middle_node(&grid);
    assert(middle == 6);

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
    int part1_sol = bfs_get_middle_node(&grid);
    printf("Part 1: %d\n", part1_sol);


    fclose(fp);
    return 0;
}
