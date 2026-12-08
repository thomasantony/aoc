#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXINPUTSIZE 65536
#define MAXGRIDSIZE 255

typedef struct {
  const char *data;
  size_t len;
} Str_t;

typedef struct {
  int data[MAXGRIDSIZE][MAXGRIDSIZE];
  size_t ncols;
  size_t nrows;
} Grid_t;

Str_t str(const char* s)
{
    return (Str_t){
        .data = s,
        .len = strlen(s),
    };
}

static inline int read_file(const char *filename, Str_t *output) {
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

static inline int read_file_by_line(const char *filename, 
        int (*parse_line)(const char* str, void* context), void* context) {
  static char LINE[65535] = {0};

  FILE *fp = fopen(filename, "r");
  // Always check for NULL
  if (fp == NULL) {
    perror("Error opening file");
    return -1;
  }

  while(fgets(LINE, 65535, fp) != NULL)
  {
      if(parse_line(LINE, context) != 0)
      {
          fprintf(stderr, "parse_line callback returned error\n");
          return -1;
      }
  }

  // Close the stream to flush buffers and free resources
  fclose(fp);
  return 0;
}

static inline Grid_t *read_grid(const Str_t *input, Grid_t *output) {
  if (output == NULL) {
    fprintf(stderr, "output pointer cannot be NULL");
    return NULL;
  }
  size_t row = 0;
  size_t col = 0;

  const char *ptr = input->data;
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

static inline Str_t join_lines(const Str_t* s, char* out)
{
    size_t j = 0;
    for(size_t i = 0; i < s->len; i++)
    {
        if(s->data[i] != '\n')
        {
            out[j++] = s->data[i];
        }
    }
    return (Str_t){.data = out, .len=j };
}
