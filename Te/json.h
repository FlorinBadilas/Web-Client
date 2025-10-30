#ifndef JSON_H
#define JSON_H

#include "parson.h"

char *json_build_login(const char *username, const char *password);

char *json_build_user(const char *username, const char *password);

char *json_build_movie(const char *title, int year,
                       const char *description, double rating);

char *json_build_collection(const char *title,
                            const int *movie_ids, size_t count);

char *json_build_login_with_admin(const char *user,
                                  const char *pass,
                                  const char *admin_user);

JSON_Value *json_parse_value(const char *json_str);
void        json_free_value(JSON_Value *value);

#endif 
