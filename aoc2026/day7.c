// INCOMPLETE - only works for part 1!
#include "aoc.h"
#include <stdio.h>
#include <string.h>
#include <regex.h>
#include <assert.h>

enum OpKind {
    INVALID,
    OP_BETWEEN,
    OP_RELPOS,
    OP_ABSPOS,
};


typedef struct {
    int item;
    enum OpKind kind;
    int arg1;
    int arg2;
    int arg3;
} Instruction;


typedef struct {
    int x;
    int y;
} Point;

static const char* ITEMS[1024] = {0};
static Instruction INST[1024] = {0};
static int num_items = 0;

// Get item index by name
int get_item_index(const char* name)
{
    for(int i = 0; i < num_items; i++)
    {
        if(strcmp(ITEMS[i], name) == 0)
        {
            return i;
        }

    }
    return -1;
}

// Adds a new item to list and returns its index
int add_item(const char* name)
{
    // No checks. Can add duplicates
    int idx = get_item_index(name);
    if(idx == -1)
    {
        ITEMS[num_items] = name;
        return num_items++;
    }else{
        return idx;
    }
}

int parse_line(const char* line, void* context)
{
    (void)context;
    regex_t r_abspos, r_relpos, r_between;
    if(regcomp(&r_abspos, "([A-Z]+) is at ([[:digit:]+-]+),([[:digit:]+-]+)", REG_EXTENDED) != 0) {
        return 1;
    }

    if(regcomp(&r_relpos, "([A-Z]+) is ([[:digit:]+-]+),([[:digit:]+-]+) from ([A-Z]+)", REG_EXTENDED) != 0) {
        return 1;
    }

    if(regcomp(&r_between, "([A-Z]+) is between ([A-Z]+) and ([A-Z]+)", REG_EXTENDED) != 0) {
        return 1;
    }

    size_t max_groups = 5;
    regmatch_t matches[5];
    if (regexec(&r_abspos, line, max_groups, matches, 0) == 0) {
        int len = matches[1].rm_eo - matches[1].rm_so;
        char *name = strndup(line + matches[1].rm_so, len);

        int x = (int)strtol(line + matches[2].rm_so, NULL, 10);
        int y = (int)strtol(line + matches[3].rm_so, NULL, 10);

        int item = add_item(name);
        Instruction inst = {
            .item = item,
            .kind = OP_ABSPOS,
            .arg1 = x,
            .arg2 = y,
        };
        INST[item] = inst;
    }
    if (regexec(&r_relpos, line, max_groups, matches, 0) == 0) {
        int len = matches[1].rm_eo - matches[1].rm_so;
        char *name = strndup(line + matches[1].rm_so, len);

        int x = (int)strtol(line + matches[2].rm_so, NULL, 10);
        int y = (int)strtol(line + matches[3].rm_so, NULL, 10);

        len = matches[4].rm_eo - matches[4].rm_so;
        char* target_name = strndup(line + matches[4].rm_so, len);

        int item = add_item(name);
        int target = add_item(target_name);
        Instruction inst = {
            .item = item,
            .kind = OP_RELPOS,
            .arg1 = x,
            .arg2 = y,
            .arg3 = target,
        };
        INST[item] = inst;
    }
    if (regexec(&r_between, line, max_groups, matches, 0) == 0) {
        int len = matches[1].rm_eo - matches[1].rm_so;
        char *name = strndup(line + matches[1].rm_so, len);

        len = matches[2].rm_eo - matches[2].rm_so;
        char* item1_name = strndup(line + matches[2].rm_so, len);

        len = matches[3].rm_eo - matches[3].rm_so;
        char* item2_name = strndup(line + matches[3].rm_so, len);

        int item = add_item(name);
        int item1 = add_item(item1_name);
        int item2 = add_item(item2_name);
        Instruction inst = {
            .item = item,
            .kind = OP_BETWEEN,
            .arg1 = item1,
            .arg2 = item2,
        };
        INST[item] = inst;
    }

    return 0;
}

Point get_pos(int item)
{
    Instruction* inst = &INST[item];
    switch(inst->kind)
    {
        case OP_ABSPOS:
        {
            return (Point){
                .x = inst->arg1,
                .y = inst->arg2,
            };
        }
        case OP_RELPOS:
        {
            Point target_pos = get_pos(inst->arg3);
            return (Point){
                .x = target_pos.x + inst->arg1,
                .y = target_pos.y + inst->arg2,
            };
        }
        case OP_BETWEEN:
        {
            Point target1_pos = get_pos(inst->arg1);
            Point target2_pos = get_pos(inst->arg2);
            return (Point){
                .x = (target1_pos.x + target2_pos.x)/2,
                .y = (target1_pos.y + target2_pos.y)/2,
            };

        }
        default:
        {
            fprintf(stderr, "Invalid type!");
            abort();
        }
    }
}


int main()
{

    const char* example[] = {
        "A is at 10606,13707",
        "B is +17,-161 from A",
        "C is -91,+60 from D",
        "E is at 10379,13888",
        "G is +0,-0 from H",
        "SHOVEL is between F and C",
        "F is at 9960,13817",
        "D is between E and B",
    };
    for(size_t i = 0; i < sizeof(example)/sizeof(example[0]); i++)
    {
        parse_line(example[i], NULL);
    }

    Point result = get_pos(get_item_index("SHOVEL"));
    assert(result.x == 10185);
    assert(result.y == 13797);

    // Reset globals
    num_items = 0;
    memset(INST, 0, sizeof(INST));
    memset(ITEMS, 0, sizeof(ITEMS));

    if(read_file_by_line("day7.txt", parse_line, NULL) != 0)
    {
        fprintf(stderr, "Failed to parse file\n");
        return -1;
    }
    Point part1_sol = get_pos(get_item_index("SHOVEL"));
    printf("Result = %d,%d\n", part1_sol.x, part1_sol.y);
    
}
