#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define MAXCALCVALUE 10000

enum ActionKind {
    OP_APPEND,
    OP_MUL,
    OP_DIV,
    OP_REPLACE,
    OP_OCT,
    OP_BKSP,
};

typedef struct {
    int kind;
    int op1;
    int op2;
} Action;

typedef int Node;

typedef struct {
    Action* actions;
    size_t len;
} ActionSet;


int apply_action(Node node_val, const Action* action)
{
    char tmp_buf[16];
    switch(action->kind)
    {
        case OP_APPEND: 
            return node_val*10 + action->op1;
        
        case OP_MUL:
            return node_val * action->op1;

        case OP_DIV: 
            return node_val / action->op1;

        case OP_REPLACE: {
            // 1. Convert decimal int to string
            int len = snprintf(tmp_buf, sizeof(tmp_buf), "%d", node_val);

            char find = action->op1 + '0';
            char replace = action->op2 + '0';
            for(int i = 0; i < len; i++)
            {
                if(tmp_buf[i] == find)
                {
                    tmp_buf[i] = replace;
                }
            }
            return atoi(tmp_buf);
        }
        case OP_OCT: 
        {
            // 1. Convert decimal int to octal string
            snprintf(tmp_buf, sizeof(tmp_buf), "%o", node_val);

            // 2. Parse that string back into a decimal int
            return atoi(tmp_buf);
        }

        case OP_BKSP: 
            return node_val / 10;

        default:
            fprintf(stderr, "Invalid action kind: %d\n", action->kind);
            abort(); 
    }

}

const bool* bfs_find_reachable(Node node, const ActionSet* valid_actions, int num_steps){
    // Define these as static as these are pretty big for the stack
    static bool seen[MAXCALCVALUE];
    static Node frontier[MAXCALCVALUE + 1];
    static Node next_frontier[MAXCALCVALUE + 1];

    memset(seen, 0, sizeof(seen));
    memset(frontier, -1, sizeof(frontier));
    memset(next_frontier, -1, sizeof(next_frontier));

    size_t idx = 0;
    seen[node] = true;
    frontier[0] = node;

    Node* p_frontier = frontier;
    Node* p_next_frontier = next_frontier;
    while(num_steps > 0)
    {
        idx = 0;
        // Index for next_frontier
        size_t j = 0;
        while(true)
        {
            Node current_node = p_frontier[idx++];
            if(current_node < 0)
            {
                break;
            }


            for(size_t action_idx = 0; action_idx<valid_actions->len; action_idx++)
            {
                Node new_node = apply_action(current_node, &valid_actions->actions[action_idx]);

                if (new_node >= 0 && new_node < MAXCALCVALUE && !seen[new_node])
                {
                    seen[new_node] = true;
                    p_next_frontier[j++] = new_node;
                }
            }
        }
        // Nothing more to expand. So stop
        if(j == 0)
        {
            break;
        }
        // we swap pointers and then start next iteration
        // "terminate" with -1
        p_next_frontier[j] = -1;

        Node* tmp = p_frontier;
        p_frontier = p_next_frontier;
        p_next_frontier = tmp;

        num_steps--;
    }
    
    return seen;
}

int sum_seen_values(const bool* seen)
{
    int total = 0;
    for(int i = 0; i < MAXCALCVALUE; i++)
    {
        if(seen[i]) total += i;
    }
    return total;

}

int part1(const ActionSet* actions)
{
    const bool* seen = bfs_find_reachable(0, actions, 3);
    return sum_seen_values(seen);
}

int part2(const ActionSet* actions)
{
    const bool* seen = bfs_find_reachable(0, actions, MAXCALCVALUE);
    return sum_seen_values(seen);
}

int main()
{
    // [9] [*9] [/2] [1->9] [oct] [bksp]
    Action example_action_list[] = {
        {.kind = OP_APPEND, .op1 = 9},
        {.kind = OP_MUL, .op1 = 9},
        {.kind = OP_DIV, .op1 = 2},
        {.kind = OP_REPLACE, .op1 = 1, .op2 = 9},
        {.kind = OP_OCT},
        {.kind = OP_BKSP},
    };
    ActionSet example_actions = (ActionSet){
        .actions = example_action_list,
        .len = sizeof(example_action_list) / sizeof(Action),
    };

    // Examples from problem statement
    assert(part1(&example_actions) == 4268);
    assert(part2(&example_actions) == 35332647);

    // Problem input
    // [oct] [0->7] [1->9] [bksp] [*9] [/2] [4] [9] [*8]
    Action input_action_list[] = {
        {.kind = OP_OCT},
        {.kind = OP_REPLACE, .op1 = 0, .op2 = 7},
        {.kind = OP_REPLACE, .op1 = 1, .op2 = 9},
        {.kind = OP_BKSP},
        {.kind = OP_MUL, .op1 = 9},
        {.kind = OP_DIV, .op1 = 2},
        {.kind = OP_APPEND, .op1 = 4},
        {.kind = OP_APPEND, .op1 = 9},
        {.kind = OP_MUL, .op1 = 8},
    };
    ActionSet input_actions = (ActionSet){
        .actions = input_action_list,
        .len = sizeof(input_action_list) / sizeof(Action),
    };

    printf("Part 1: %d\n", part1(&input_actions));
    printf("Part 2: %d\n", part2(&input_actions));
}
