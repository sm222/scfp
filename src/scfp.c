# include "scfp_config.h"
# include <stdlib.h>
# include <unistd.h>
# include <fcntl.h>

#include "gnl.h"


//*
static size_t _read_file(const int fd, scfp_real_data_t* file) {
  size_t i = 0;
  size_t size = 40;
  file->data.raw = calloc(size, sizeof(char*));
  const char* line = NULL;
  do {
    line = get_next_line(fd);
    file->data.raw[i] = (char*)line;
    if (line) {i++;}
    if (line && i > size / 2) {
      char* test = strrchr(line, '\r');
      if (*(test + 1) == '\n') {
        fprintf(stderr, "rm \\r\n");
        memcpy(test, "\n", 2);
      }
      file->data.raw = realloc(file->data.raw, ((size * 2) * sizeof(char*)));
      if (file->data.raw) {
        perror("realloc");
      }
      memset(file->data.raw + size, 0, sizeof(char*) * size);
      size *= 2;
    }
  } while (line);
  file->data.alocSize = size;
  return i;
}


static char* s_strdup(const char* const s) {
  ssize_t l = s_strlen(s);
  if (l == -1)
    return NULL;
  char* str = calloc(l + 1, sizeof(char));
  if (str) {
    memcpy(str, s, l);
  }
  return str;
}


scfp_real_data_t* _open_file(const char* name, int mode) {
  scfp_real_data_t* file = NULL;
  if (mode < 1 || mode > 3) {
    fprintf(stderr, "unknow mode %d\n", mode);
    return NULL;
  }
  file = calloc(1, sizeof(*file));
  if (!file) { return NULL; }
  file->status = scfp_valid_file;
  file->data.mode = mode;
  const int fd = open(name, O_RDONLY);
  if (fd <= 0) {
    perror(name);
    return file;
  }
  file->data.name = s_strdup(name);
  file->data.nbLine = _read_file(fd, file);
  return file;
}


void  _close_file(scfp_real_data_t* file) {
  if (!file) {
    fprintf(stderr, "scfp: no file to close\n");
    return ;
  }
  for (size_t i = 0; file->data.raw[i]; i++) {
    free(file->data.raw[i]);
  }
  free(file->data.raw);
  free(file->data.name);
  free(file);
}


static inline bool _valid(int prev, int now) {
  if (now == scfp_invalid_line || now == scfp_unknow_line)
    return false;
  if (now == scfp_next_value) {
    if (prev == scfp_var_line || prev == scfp_next_value) {
      return true;
    }
    return false;
  }
  return now >= 0 ? true : false;
}


static bool is_type_valid(scfp_real_data_t* file, scfp_rules_t* rules) {
  const char* test = strrchr(file->data.name, '.');
  if (test == NULL) {
    return false;
  }
  for (size_t i = 0; rules->validFiles[i]; i++) {
    if (strcmp(test + 1, rules->validFiles[i]) == 0) {
      return true;
    }
  }
  return false;
}

scfp_parsing  _parse_file(scfp_real_data_t* file, scfp_rules_t* rules) {
  size_t i = 0;
  if (!is_type_valid(file, rules)) {
    fprintf(stderr, "scfp: file formart is not valid\n");
    return 1;
  }
  int prev = scfp_empty_line;
  while (file->data.raw[i]) {
    const char* l = file->data.raw[i];
    const int line = _is_line_valid(l);
    if (!_valid(prev, line)) {
      fprintf(stderr, "scfp: invalid config file error: %s\n" \
        "%s:%zu - > %s\n", scfp_parsing_msg[(prev * -1)], file->data.name, i + 1, l);
        file->status = scfp_invalid_file;
      return 1;
    }
    if (line == scfp_var_line) {
      ssize_t t = 0;
      _get_value(file, &t, l, rules);
    }
    i++;
    prev = line;
  }
  return 0;
}


ssize_t _dstr(constDoubleString_t s) {
  ssize_t i = !s ? -1 : 0;
  if (i == -1) {
    return i;
  }
  while (s[i]) {
    i++;
  }
  return i;
}


ssize_t _cp_doubleString(doubleString_t* dest, constDoubleString_t src) {
  ssize_t l = _dstr(src);
  *dest = calloc(l + 1, sizeof(*dest));
  const ssize_t size = l;
  while (l--) {
    (*dest)[l] = s_strdup(src[l]);
  }
  return size;
}


void  _free_doubleString(doubleString_t str) {
  size_t i = 0;
  for (; str[i]; i++) {
    free(str[i]);
  }
  free(str);
}


scfp_rules_t* _init_rule(name_t name, constDoubleString_t files, constDoubleString_t keywords, constDoubleString_t vars, char escape) {
  scfp_rules_t* rule = calloc(1, sizeof(*rule));
  if (!rule) {
    perror("calloc");
    return NULL;
  }
  rule->name = s_strdup(name);
  _cp_doubleString(&rule->validFiles, files);
  rule->keywordSize = _cp_doubleString(&rule->keywords, keywords);
  rule->varSize = _cp_doubleString(&rule->reserveVars, vars);
  rule->escape = escape;
  return rule;
}


void  _end_rule(scfp_rules_t* rule) {
  _free_doubleString(rule->keywords);
  _free_doubleString(rule->reserveVars);
  _free_doubleString(rule->validFiles);
  free(rule->name);
  free(rule);
}


const char* _read_line(scfp_real_data_t* file) {
  if (!file) { return NULL; }
  if (file->data.i >= file->data.nbLine) { return NULL; }
  return file->data.raw[file->data.i++];
}


const char* _read_predefine_var(scfp_rules_t* rules, const char* const name) {
  const ssize_t nameLen = find_var_len(name);
  for (size_t i = 0; i < rules->varSize; i++) {
    if (strncmp(name, rules->reserveVars[i], nameLen) == 0 \
      && rules->reserveVars[i][nameLen] == ':') {
        return rules->reserveVars[i] + nameLen + 1;
    }
  }
  return "";
}

# include "scfp_types.h"
# include <errno.h>


int scfp_pars_file(scfp_file file, scfp_rule rule) {
  if (!file || !rule) {
    TEST_FILE_RULE(file, rule);
    return -1;
  }
  return _parse_file((scfp_real_data_t*)file, (scfp_rules_t*)rule);
}


const char* scfp_get_value(scfp_file file, scfp_rule rule, const char* const name) {
  if (!file || !rule || !name) {
    fprintf(stderr, "scfp: missing info\n");
    return "";
  }
  scfp_real_data_t* c_file  = file;
  scfp_rules_t*     c_rule  = rule;
  //
  memset(c_file->buffer, 0, SCFP_VAR_SIZE);
  if (c_file->status == scfp_buffer_full) {
    c_file->status = scfp_valid_file;
    fprintf(stderr, "scfp: buffer is full\n");
  }
  if (c_file->status) {
    fprintf(stderr, "scfp: file not valid: %d\n", c_file->status);
    return "";
  }
  ssize_t total = 0;
  c_file->data.dep = 0;
  _get_value(c_file, &total, name, c_rule);
  if (c_file->buffer[0] == 0) {
    return _read_predefine_var(c_rule, name);
  }
  return c_file->buffer;
}

ssize_t scfp_is_var_in_file(scfp_file file, const char* const name) {
  if (!name || !file) {
    return -1;
  }
  scfp_real_data_t* c_file = file;
  const size_t nameLen = find_var_len(name);
  ssize_t i = 0;
  while (c_file->data.raw[i]) {
    if (strncmp(c_file->data.raw[i], name, nameLen) == 0 && \
      c_file->data.raw[i][nameLen] == ':') {
        return i;
    }
    i++;
  }
  return -1;
}


scfp_file   scfp_open_file(const char* path, int mode) {
  return _open_file(path, mode);
}


scfp_rule    scfp_init_rule(const char* name,
    const char* const* filesEx, const char* const* validKeywords,
    const char* const* preDefineVar, char escapeCar) {
  //
  scfp_rules_t* rules = _init_rule(name, filesEx, validKeywords, preDefineVar, escapeCar);
  if (!rules || !rules->name || !rules->validFiles || !rules->keywords || !rules->reserveVars) {
    if (rules) {
      _end_rule(rules);
    }
    fprintf(stderr, "scfp: faild to init rules %s\n", strerror(errno));
    return NULL;
  }
  return rules;
}

void   scfp_show_file(scfp_file file) {
  scfp_real_data_t* c_file  = file;
  for (size_t i = 0; i < c_file->data.alocSize; i++) {
    const ssize_t j = s_strlen(c_file->data.raw[i]);
    if (j != -1)
      fprintf(stderr, "[%.2zu]%.*s|\n", i, (int)j - 1, c_file->data.raw[i]);
  }
}


void scfp_close_file(scfp_file file) {
  _close_file(file);
}


void scfp_end_rule(scfp_rule rule) {
  if (rule) {
    _end_rule(rule);
  }
  else {
    fprintf(stderr, "scfp: no rule to free\n");
  }
}


bool    scfp_set_context(scfp_rule rule, void* context) {
  if (!rule || !context) {
    fprintf(stderr, "scfp: setmissing value\n");
    return false;
  }
  _scfp_set_context(rule, context);
  return true;
}


bool    scfp_set_ft(size_t i, scfp_rule rule, keywordFt ft) {
  if (i >= SCFP_MAX_KEYWORDS || !rule || !ft) {
    fprintf(stderr, "scfp: invalid value\n");
    return false;
  }
  _scfp_set_ft(i, rule, ft);
  return true;
}


ssize_t      add_to_buffer(strs* dest, const char* str) {
  if (SCFP_VAR_SIZE - (int)(*dest->current) < 0) {
    fprintf(stderr, "scfp: buffer full\n");
    return 0;
  }
  const ssize_t len = s_strlen(str) + 1;
  if ((int)(*dest->current + len) >= SCFP_VAR_SIZE) {
    fprintf(stderr, "scfp: can't add str\n");
    return 0;
  }
  memcpy((dest->buff + *dest->current), str, len);
  return len;
}

#include "scfp_write.h"


ssize_t  scfp_add_to_var_end(scfp_file file, const char* var, const char* value) {
  if (!file || !var || !value) {
    fprintf(stderr, "scfp: missing data\n");
    return -1;
  }
  scfp_real_data_t* c_file  = file;
  if (c_file->data.mode == scfp_read) {
    fprintf(stderr, "scfp: read only mode\n");
    return -1;
  }
  return 0;
}


static int _test_input(scfp_file file, const char* var, const char* value) {
  if (!file || !var || !value) {
    fprintf(stderr, "scfp: missing data\n");
    return 1;
  }
  scfp_real_data_t* c_file  = file;
  if (c_file->data.mode == scfp_read) {
    fprintf(stderr, "scfp: read only mode\n");
    return 1;
  }
  return 0;
}

int  scfp_add_to_var_first(scfp_file file, const char* var, const char* value) {
  if (_test_input(file, var, value))
    return 1;
  _scfp_add_to_var_first(file, var, value);
  return 0;
}


int  scfp_add_to_var_last(scfp_file file, const char* var, const char* value) {
  if (_test_input(file, var, value))
    return 1;
  _scfp_add_to_var_last(file, var, value);
  return 0;
}

int  scfp_rm_to_var_first(scfp_file file, const char* const var) {
  if (_test_input(file, var, "")) {
    return 1;
  }
  return _scfp_rm_to_var_first(file, var);
}

int  scfp_rm_to_var_last(scfp_file file, const char* const var) {
  if (_test_input(file, var, "")) {
    return 1;
  }
  return _scfp_rm_to_var_last(file, var);
}

bool scfp_rm_var_data(scfp_file file, const char* const name) {
  if (!file) {
    fprintf(stderr, "missing file\n");
    return false;
  }
  return _scfp_rm_var_data(file, name);
}


bool  scfp_add_var(scfp_file file, const char* const name) {
  if (!file) {
    fprintf(stderr, "missing file\n");
    return false;
  }
  return _scfp_add_var(file, name);
}


bool  scfp_rm_var(scfp_file file, const char* const name) {
  if (!file) {
    fprintf(stderr, "missing file\n");
    return false;
  }
  return _scfp_remove_var(file, name);
}



int  scfp_export_file(scfp_file file) {
  if (!file) {
    return 1;
  }
  scfp_real_data_t* c_file  = file;
  const int fd = open(c_file->data.name, O_CREAT | O_TRUNC | O_RDWR, 0644);
  if (fd <= 0) {
    perror(c_file->data.name);
    return 1;
  }
  fprintf(stderr, "-> %zu\n", c_file->data.nbLine);
  for (size_t i = 0; c_file->data.raw[i]; i++) {
    const size_t l = s_strlen(c_file->data.raw[i]);
    write(fd, c_file->data.raw[i], l);
  }
  close(fd);
  return 0;
}