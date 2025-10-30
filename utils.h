#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include "parson.h"

#define BASE_URL "http://63.32.125.183:8081"

char *http_get          (const char *endpoint, long *status_code);
char *http_post         (const char *endpoint, const char *body, long *status_code);
char *http_put          (const char *endpoint, const char *body, long *status_code);
char *http_delete       (const char *endpoint, long *status_code);

char *http_get_auth     (const char *endpoint, const char *token, long *status_code);
char *http_post_auth    (const char *endpoint, const char *body, long *status_code);
char *http_put_auth     (const char *endpoint, const char *body, const char *token, long *status_code);
char *http_delete_auth  (const char *endpoint, const char *token, long *status_code);

char *json_build_login              (const char *username, const char *password);
char *json_build_user               (const char *username, const char *password);
char *json_build_movie              (const char *title, int year,
                                     const char *description, double rating);
char *json_build_collection         (const char *title,
                                     const int *movie_ids, size_t count);
char *json_build_login_with_admin   (const char *user, const char *pass,
                                     const char *admin_user);

JSON_Value *json_parse_value        (const char *json_str);
void        json_free_value         (JSON_Value *value);

#endif 
