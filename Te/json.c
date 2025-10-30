#include "json.h"

char *json_build_login(const char *username, const char *password) {
    JSON_Value  *root = json_value_init_object();
    JSON_Object *o    = json_value_get_object(root);
    json_object_set_string(o, "username", username);
    json_object_set_string(o, "password", password);
    char *s = json_serialize_to_string(root);
    json_value_free(root);
    return s;
}

char *json_build_user(const char *username, const char *password) {
    return json_build_login(username, password);
}

char *json_build_movie(const char *title, int year,
                       const char *description, double rating) {
    JSON_Value  *root = json_value_init_object();
    JSON_Object *o    = json_value_get_object(root);
    json_object_set_string(o, "title",       title);
    json_object_set_number(o, "year",        year);
    json_object_set_string(o, "description", description);
    json_object_set_number(o, "rating",      rating);
    char *s = json_serialize_to_string(root);
    json_value_free(root);
    return s;
}

char *json_build_collection(const char *title,
                            const int *movie_ids, size_t count) {
    JSON_Value  *root    = json_value_init_object();
    JSON_Object *o       = json_value_get_object(root);
    JSON_Value  *arr_val = json_value_init_array();
    JSON_Array  *arr     = json_value_get_array(arr_val);
    json_object_set_string(o, "title", title);
    for (size_t i = 0; i < count; i++)
        json_array_append_number(arr, movie_ids[i]);
    json_object_set_value(o, "movie_ids", arr_val);
    char *s = json_serialize_to_string(root);
    json_value_free(root);
    return s;
}

char *json_build_login_with_admin(const char *user,
                                  const char *pass,
                                  const char *admin_user) {
    JSON_Value  *root = json_value_init_object();
    JSON_Object *o    = json_value_get_object(root);
    json_object_set_string(o, "username",       user);
    json_object_set_string(o, "password",       pass);
    json_object_set_string(o, "admin_username", admin_user);
    char *s = json_serialize_to_string_pretty(root);
    json_value_free(root);
    return s;
}

JSON_Value *json_parse_value(const char *json_str) {
    return json_parse_string(json_str);
}

void json_free_value(JSON_Value *value) {
    if (value) json_value_free(value);
}
