#include "scfp_write.h"
#include <stdlib.h>

static size_t get_var_len(scfp_real_data_t* file, size_t index) {
  size_t i = 0;
  while (_is_line_valid(file->data.raw[index + i]) == scfp_next_value) {
    i++;
  }
  //fprintf(stderr, "^%s\n", file->data.raw[index + i - 1]);
  return i;
}


inline static void null_end(scfp_real_data_t* file) {
  file->data.raw[file->data.nbLine] = NULL;
}

#define null_endl null_end(file)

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
  file->data.raw[p] = calloc(sizeof(char), len + 4);
  if (!file->data.raw[p]) {
    return 1;
  }
  snprintf(file->data.raw[p], len + 4, "  %s\n", s);
  return 0;
}


static int _grow_file(scfp_real_data_t* file) {
  if (file->data.nbLine > file->data.alocSize / 2) {
    file->data.raw = realloc(file->data.raw, sizeof(*file->data.raw) * (file->data.alocSize * 2));
    if (!file->data.raw) {
      file->status = scfp_corruption;
      return 1;
    }
    file->data.alocSize *= 2;
  }
  return 0;
}

int  _scfp_add_to_var_first(scfp_real_data_t* file, const char* const var, const char* const data) {
  const ssize_t varP = find_var(file, var);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't add to %s\n", var);
    return -1;
  }
  if (_grow_file(file)) {
    fprintf(stderr, "scfp: grow_file\n");
    return 1;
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
  if (_grow_file(file)) {
    fprintf(stderr, "scfp: grow_file\n");
    return 1;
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


bool _scfp_add_var(scfp_real_data_t* file, const char* const name) {
  if (_grow_file(file)) {
    fprintf(stderr, "scfp: grow_file\n");
    return false;
  }
  if (!name) {
    fprintf(stderr, "scfp: missing name\n");
    return false;
  }
  if (find_var(file, name) > -1) {
    fprintf(stderr, "scfp: %s allready in file\n", name);
    return false;
  }
  size_t nameLen = strlen(name);
  file->data.raw[file->data.nbLine] = calloc(2, sizeof(char));
  file->data.raw[file->data.nbLine + 1] = calloc(nameLen + 3, sizeof(char));
  if (!file->data.raw[file->data.nbLine] || !file->data.raw[file->data.nbLine + 1]) {
    return false;
  }
  //
  file->data.raw[file->data.nbLine][0] = '\n';
  snprintf(file->data.raw[file->data.nbLine + 1], nameLen + 3, "%s:\n", name);
  file->data.nbLine += 2;
  return true;
}

bool _scfp_rm_var_data(scfp_real_data_t* file, const char* const name) {
  const ssize_t varP = find_var(file, name);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't find %s\n", name);
    return false;
  }
  const size_t dell = get_var_len(file, varP + 1);
  //fprintf(stderr, "dell -> %zu\n", dell);
  if (dell) {
    const size_t move = file->data.nbLine - (varP + 1 + dell);
    //fprintf(stderr, "mv-> %zu\n", dell);
    for (size_t i = 0; i < dell; i++) {
      free(file->data.raw[i + varP + 1]);
      file->data.raw[i + varP + 1] = NULL;
    }
    memmove(file->data.raw + varP + 1, file->data.raw + dell + varP + 1, move * sizeof(char*));
    memset(file->data.raw + varP + 1 + move, 0, dell * sizeof(char*));
    file->data.nbLine -= dell;
  }
  return true;
}

bool _scfp_remove_var(scfp_real_data_t* file, const char* const name) {
  const ssize_t varP = find_var(file, name);
  if (varP == -1) {
    fprintf(stderr, "scfp: can't find %s\n", name);
    return false;
  }
  const size_t dell = get_var_len(file, varP + 1) + 1;
  const size_t remid = file->data.nbLine - (varP + dell);
  for (size_t i = 0; i < dell; i++) {
    free(file->data.raw[i + varP]);
    file->data.raw[i + varP] = NULL;
  }
  memmove(file->data.raw + varP, file->data.raw + dell + varP, remid * sizeof(char*));
  memset(file->data.raw + dell + varP, 0, (remid) * sizeof(char*));
  file->data.nbLine -= dell;
  return true;
}