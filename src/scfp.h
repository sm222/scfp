#ifndef  _LIB_SCFP_H_
# define _LIB_SCFP_H_

# include "scfp_types.h"

# ifdef __cplusplus
extern "C" {
# endif

scfp_file    scfp_open_file(const char* path, int mode);
scfp_rule    scfp_init_rule(const char* name,
          const char* const* filesEx, const char* const* validKeywords,
          const char* const* preDefineVar, char escapeCar);

int          scfp_export_file(scfp_file file);
//int        scfp_export_file_new(scfp_file file, const char* const path);

//*          //
int          scfp_pars_file(scfp_file file, scfp_rule rule);
const char*  scfp_get_value(scfp_file file, scfp_rule rule, const char* name);
//*          //
ssize_t      scfp_is_var_in_file(scfp_file file, const char* const name);
//*          //
bool         scfp_set_context(scfp_rule rule, void* context);
bool         scfp_set_ft(size_t i, scfp_rule rule, keywordFt ft);
//*          //
void         scfp_close_file(scfp_file file);
void         scfp_end_rule(scfp_rule rule);
//*          //
ssize_t      add_to_buffer(strs* dest, const char* str);
//*          //
bool         scfp_add_var(scfp_file file, const char* const name);
bool         scfp_rm_var(scfp_file file, const char* const name);
//*          //
bool         scfp_rm_var_data(scfp_file file, const char* const name);
//*          //
int          scfp_add_to_var_first(scfp_file file, const char* var, const char* value);
int          scfp_add_to_var_last(scfp_file file, const char* var, const char* value);
//*          //
int          scfp_rm_to_var_first(scfp_file file, const char* const var);
int          scfp_rm_to_var_last(scfp_file file, const char* const var);

void         scfp_show_file(scfp_file file);




# ifdef __cplusplus
}


# endif

#endif