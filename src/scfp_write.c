#include "scfp_write.h"
#include <stdlib.h>


static int move_down(scfp_real_data_t* file, const size_t insert) {
  const size_t sizeToMove = file->data.nbLine - insert;
  memcpy(file->data.raw + insert + 1, file->data.raw + insert, (sizeof(char*) * sizeToMove));
  file->data.nbLine++;
  file->data.raw[insert] = NULL;
  return 0;
}

static int copy(scfp_real_data_t* file, const size_t p, const char* const s) {
  const size_t len = strlen(s);
  if (file->data.raw[p] != NULL) {
    fprintf(stderr, "scfp: line not empty %zu\n", p);
    return  2;
  }
  file->data.raw[p] = calloc(sizeof(char), len + 1);
  if (!file->data.raw[p]) {
    return 1;
  }
  memcpy(file->data.raw[p], s, len);
  return 0;
}

int  _scfp_add_to_var_first(scfp_real_data_t* file, const char* const var, const char* const data) {
  const ssize_t varP = find_var(file, var);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't add to %s\n", var);
    return -1;
  }
  if (file->data.nbLine > file->data.alocSize / 2) {
    file->data.raw = realloc(file->data.raw, sizeof(*file->data.raw) * (file->data.alocSize * 2));
    if (!file->data.raw) {
      file->status = scfp_corruption;
      return -1;
    }
  }
  move_down(file, varP + 1);
  copy(file, varP + 1, data);
  return 0;
}


int  _scfp_add_to_var_last(scfp_real_data_t* file, const char* const var, const char* const data) {
  const ssize_t varP = find_var(file, var);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't add to %s\n", var);
    return -1;
  }
  if (file->data.nbLine > file->data.alocSize / 2) {
    file->data.raw = realloc(file->data.raw, sizeof(*file->data.raw) * (file->data.alocSize * 2));
    if (!file->data.raw) {
      file->status = scfp_corruption;
      return -1;
    }
  }
  int shift = varP + 1;
  while (_is_line_valid(file->data.raw[shift]) == scfp_next_value) {
    shift++;
  }
  move_down(file, shift);
  copy(file, shift, data);
  return 0;
}

static int rm(scfp_real_data_t* file, size_t index) {
  free(file->data.raw[index]);
  file->data.raw[index] = NULL;
  return 0;
}

static int move_up(scfp_real_data_t* file, const size_t insert) {
  const size_t sizeToMove = file->data.nbLine - insert - 1;
  memcpy(file->data.raw + insert, file->data.raw + insert + 1, (sizeof(char*) * sizeToMove));
  file->data.raw[file->data.nbLine - 1] = NULL;
  file->data.nbLine--;
  return 0;
}

static bool test_var_item(const scfp_real_data_t* file, const size_t p) {
  return _is_line_valid(file->data.raw[p]) == scfp_next_value;
}

int  _scfp_rm_to_var_first(scfp_real_data_t* file, const char* const var) {
  const ssize_t varP = find_var(file, var);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't add to %s\n", var);
    return -1;
  }
  if (test_var_item(file, varP + 1)) {
    rm(file, varP + 1);
    move_up(file, varP + 1);
  }
  return 0;
}


int  _scfp_rm_to_var_last(scfp_real_data_t* file, const char* const var) {
  const ssize_t varP = find_var(file, var);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't add to %s\n", var);
    return -1;
  }
  if (test_var_item(file, varP + 1)) {
    int shift = varP + 1;
    while (_is_line_valid(file->data.raw[shift + 1]) == scfp_next_value) {
      shift++;
    }
    rm(file, shift);
    move_up(file, shift);
  }
  return 0;
}
