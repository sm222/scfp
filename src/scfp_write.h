#ifndef  _SCFP_WRITE_H_
# define _SCFP_WRITE_H_

# include "scfp_types.h"
# include "scfp_config.h"




int  _scfp_add_to_var_first(scfp_real_data_t* file, const char* const var, const char* const data);
int  _scfp_add_to_var_last(scfp_real_data_t* file, const char* const var, const char* const data);

int  _scfp_rm_to_var_first(scfp_real_data_t* file, const char* const var);
int  _scfp_rm_to_var_last(scfp_real_data_t* file, const char* const var);

bool _scfp_rm_var_data(scfp_real_data_t* file, const char* const name);

bool _scfp_add_var(scfp_real_data_t* file, const char* const name);
bool _scfp_remove_var(scfp_real_data_t* file, const char* const name);


#endif