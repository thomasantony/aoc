#include <assert.h>
#include "aoc.h"


bool is_string_periodic(const Str_t* s, size_t p)
{
    for(size_t i=0; i < p; i++)
    {
        char ch = s->data[i];
        for(size_t idx=i; idx<s->len;idx+=p)
        {
            if(s->data[idx] =='?') continue;
            
            if ((ch != '?') && (s->data[idx] != ch))
            {
                return false;
            }

            ch = s->data[idx];
        }
    }
    return true;
}

int get_string_period(const Str_t* s)
{
    for(size_t p = 1;p<=s->len;p++)
    {
        if(is_string_periodic(s, p))
        {
            return p;
        }
    }
    return s->len;
}


static int period_of(const char* barcode)
{
    Str_t s = str(barcode);
    return get_string_period(&s);
}

// Examples from the problem statement
static void run_tests(void)
{
    assert(period_of("rgbrgbrgbr") == 3);
    assert(period_of("?rv") == 2);
    assert(period_of("o??v???y") == 5);
    assert(period_of("??bg?v??") == 4);
    assert(period_of("??b?????") == 1);
    assert(period_of("???") == 1);

    printf("All tests passed\n");
}

size_t part1_solution(const Str_t* data)
{
    size_t total = 0;
    const char* p = data->data;
    const char* end = data->data + data->len;
    while (p < end)
    {
        // The last line may have no trailing '\n'
        const char* nl = memchr(p, '\n', (size_t)(end - p));
        const char* stop = nl ? nl : end;

        // Use the Str_t view to pass in just the one line as input
        Str_t line = { .data = p, .len = (size_t)(stop - p) };
        total += get_string_period(&line);
        p = nl ? nl + 1 : end;
    }
    return total;
}

int main()
{
    run_tests();

    Str_t data = {0};

    if (read_file("day4.txt", &data) != 0) return 1;

    size_t part1_sol = part1_solution(&data);
    printf("Part 1: %zu\n", part1_sol);

    char part2_data_buf[data.len];
    Str_t part2_data = join_lines(&data, part2_data_buf);
    size_t part2_sol = part1_solution(&part2_data);
    printf("Part 2: %zu\n", part2_sol);
}
