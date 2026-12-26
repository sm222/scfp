# include "gnl.h"

# include <string.h>
# include <strings.h>
# include <unistd.h>
# include <stdlib.h>

typedef struct s_info {
  char*  tmp;
  char*  tmp2;
  char   readtmp[BUFFER_SIZE + 1];
  size_t rv;
  size_t  cut;
}  t_info;


static void* ft_sfree(void* ptr) {
  free(ptr);
  return NULL;
}

static char* ft_strjoin(char* sfree, char* s2) {
  size_t s1_i = strlen(sfree ? sfree : "");
  size_t s2_i = strlen(s2 ? s2 : "");
  char* new = calloc(s1_i + s2_i + 1, sizeof(char));

  if (!new) {
    sfree = ft_sfree(sfree);
    return (NULL);
  }
  while (s1_i + s2_i-- > s1_i)
    new[s1_i + s2_i] = s2[s2_i];
  while (s1_i--)
    new[s1_i] = sfree[s1_i];
  if (*new == 0)
    new = ft_sfree(new);
 // fprintf(stderr, "new>%s<new\n", new);
  ft_sfree(sfree);
  return (new);
}

static char* ft_tiny_split(char* s, size_t* cut) {
  char* new = NULL;
  size_t  i = 0;

  while (s[i])
    if (s[i++] == '\n')
      break ;
  new = calloc(i + 1, sizeof(char));
  if (!new)
    return (new = ft_sfree(new));
  *cut = i;
  while (i--)
    new[i] = s[i];
  //fprintf(stderr, "Tnew>%s<Tnew\n", new);
  return (new);
}

static char  ft_find_nl(char* s) {
  size_t  i = 0;

  while (s && s[i]) {
    if (s[i] == '\n')
      return ('\n');
    i++;
  }
  return ('0');
}

static char* safe_return(char**  book, t_info* t_val) {
  t_val->tmp = ft_tiny_split(*book, &t_val->cut);
  if (!t_val->tmp) {
    *book = ft_sfree(*book);
    return (NULL);
  }
  t_val->tmp2 = *book;
  *book = ft_strjoin(NULL, *book + t_val->cut);
  t_val->tmp2 = ft_sfree(t_val->tmp2);
  //fprintf(stderr, "line>%s<\n", t_val->tmp);
  return (t_val->tmp);
}

char* get_next_line(FILE* file) {
  static char* book = NULL;
  t_info    t_val;

  if (book == NULL) {
    book = calloc(1, 1);
  }
  t_val.rv = 0;
  while (ft_find_nl(book) == '0') {
    memset(t_val.readtmp, 0, BUFFER_SIZE + 1);
    t_val.rv = fread(t_val.readtmp, sizeof(char), BUFFER_SIZE, file);
    book = ft_strjoin(book, t_val.readtmp);
    if (!book) {
      return (NULL);
    }
    if (t_val.rv == 0)
      break ;
  }
  if (book && *book == 0) {
    book = ft_sfree(book);
    return (NULL);
  }
  return (safe_return(&book, &t_val));
}