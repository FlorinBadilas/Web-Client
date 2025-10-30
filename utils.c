#include "utils.h"
#include "helpers.h"
#include "requests.h"
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>

extern char *jwt_token;

static long parse_status(const char *response) {
    long code = 0;
    if (response) {
        const char *p = strchr(response, ' ');
        if (p) code = strtol(p + 1, NULL, 10);
    }
    return code;
}

static char *extract_body(const char *response) {
    return basic_extract_json_response((char *)response);
}

static char *send_request(const char *url, const char *body, int has_body, long *status) {
    char host[256];
    int port;
    if (sscanf(BASE_URL, "http://%255[^:]:%d", host, &port) != 2) {
        /* fallback */
        strcpy(host, "63.32.125.183");
        port = 8081;
    }

    char *message;
    if (has_body) {
        char *body_fields[1] = { (char *)body };
        if (jwt_token) {
            char *cookie = malloc(22 + strlen(jwt_token));
            strcpy(cookie, "Authorization: Bearer ");
            strcat(cookie, jwt_token);
            message = compute_post_request(host, (char *)url,
                        "application/json", body_fields, 1, &cookie, 1);
            free(cookie);
        } else {
            message = compute_post_request(host, (char *)url,
                        "application/json", body_fields, 1, NULL, 0);
        }
    } else {
        if (jwt_token) {
            char *cookie = malloc(22 + strlen(jwt_token));
            strcpy(cookie, "Authorization: Bearer ");
            strcat(cookie, jwt_token);
            message = compute_get_request(host, (char *)url,
                        NULL, &cookie, 1);
            free(cookie);
        } else {
            message = compute_get_request(host, (char *)url,
                        NULL, NULL, 0);
        }
    }

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, message);
    free(message);

    char *response = receive_from_server(sockfd);
    close_connection(sockfd);
    if (!response) {
        *status = 0;
        return NULL;
    }

    *status = parse_status(response);
    char *body_json = extract_body(response);
    free(response);
    return body_json;
}


char *http_get(const char *url, long *status) {
    return send_request(url, NULL, 0, status);
}

char *http_post(const char *url, const char *body, long *status) {
    return send_request(url, body, 1, status);
}

char *http_put(const char *url, const char *body, long *status) {
    return send_request(url, body, 1, status);
}

char *http_delete(const char *url, long *status) {
    return send_request(url, NULL, 0, status);
}

char *http_get_auth(const char *url, const char *token, long *status) {
    extern char *jwt_token;
    char *old = jwt_token;
    jwt_token = (char *)token;
    char *res = http_get(url, status);
    jwt_token = old;
    return res;
}

char *http_post_auth(const char *url, const char *body, long *status) {
    return http_post(url, body, status);
}

char *http_put_auth(const char *url, const char *body, const char *token, long *status) {
    extern char *jwt_token;
    char *old = jwt_token;
    jwt_token = (char *)token;
    char *res = http_put(url, body, status);
    jwt_token = old;
    return res;
}

char *http_delete_auth(const char *url, const char *token, long *status) {
    extern char *jwt_token;
    char *old = jwt_token;
    jwt_token = (char *)token;
    char *res = http_delete(url, status);
    jwt_token = old;
    return res;
}

char *json_build_login(const char *username, const char *password) {
    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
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
    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "title", title);
    json_object_set_number(o, "year", year);
    json_object_set_string(o, "description", description);
    json_object_set_number(o, "rating", rating);
    char *s = json_serialize_to_string(root);
    json_value_free(root);
    return s;
}

char *json_build_collection(const char *title,
                            const int *movie_ids, size_t count) {
    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "title", title);
    JSON_Value *arr_val = json_value_init_array();
    JSON_Array *arr = json_value_get_array(arr_val);
    for (size_t i = 0; i < count; i++)
        json_array_append_number(arr, movie_ids[i]);
    json_object_set_value(o, "movie_ids", arr_val);
    char *s = json_serialize_to_string(root);
    json_value_free(root);
    return s;
}

JSON_Value *json_parse_value(const char *json_str) {
    return json_parse_string(json_str);
}

void json_free_value(JSON_Value *value) {
    if (value) json_value_free(value);
}

char *json_build_login_with_admin(const char *user, const char *pass, const char *admin_user) {
    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "username", user);
    json_object_set_string(o, "password", pass);
    json_object_set_string(o, "admin_username", admin_user);
    char *s = json_serialize_to_string_pretty(root);
    json_value_free(root);
    return s;
}
