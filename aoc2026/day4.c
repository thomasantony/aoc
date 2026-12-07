#include <assert.h>
#include "aoc.h"


int get_string_period(const Str_t* s)
{
    // Find indices of all the non-'?' chars
    size_t valid_chars[s->len];
    bool invalid_periods[s->len+1];
    memset(invalid_periods, 0, sizeof(invalid_periods));

    size_t num_chars = 0;
    for(size_t i = 0; i < s->len; i++)
    {
        if(s->data[i] != '?')
        {
            valid_chars[num_chars++] = i;
        }
    }

    // Now for each pair, figure out which periods are ruled out
    for(size_t i = 0; i < num_chars; i++)
    {
        for(size_t j = i; j < num_chars; j++)
        {
            char ch1 = s->data[valid_chars[i]];
            char ch2 = s->data[valid_chars[j]];
            bool is_match = (ch1 == ch2);
            // if not a conflict, then they do not rule out any periods
            if(is_match){
                continue;
            }

            size_t dist = valid_chars[j] - valid_chars[i];
            if (invalid_periods[dist])
            {
                continue;
            }
            invalid_periods[dist] = true;
        }
    }

    for (size_t p=1; p < s->len; p++)
    {
        bool is_ok = true;
        size_t d = p;
        // Check all multiples of p
        while (d < s->len)
        {
            if(invalid_periods[d] == true)
            {
                is_ok = false;
                break;
            }
            d += p;
        }
        if(is_ok)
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

    char part2_data_buf[data.len+1];
    Str_t part2_data = join_lines(&data, part2_data_buf);
    size_t part2_sol = part1_solution(&part2_data);
    printf("Part 2: %zu\n", part2_sol);
}
