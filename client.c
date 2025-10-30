#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "client.h"
#include "utils.h"

char *jwt_token = NULL;
bool running = true;
char *admin_username = NULL;

static char *read_line(void) {
    char *line = NULL;
    size_t len = 0;
    if (getline(&line, &len, stdin) == -1) {
        free(line);
        return NULL;
    }
    size_t l = strlen(line);
    if (l > 0 && line[l - 1] == '\n') line[l - 1] = '\0';
    return line;
}

void login_admin(void) {
    printf("username = "); fflush(stdout);
    char *u = read_line();
    if (!u) return;
    free(admin_username);
    admin_username = strdup(u);
    printf("password = "); fflush(stdout);
    char *p = read_line();
    if (!p) { free(u); return; }
    char *body = json_build_login(u, p);
    free(u); free(p);
    long status = 0;
    char *resp = http_post("/api/v1/tema/admin/login", body, &status);
    free(body);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void logout_admin(void) {
    long status = 0;
    char *resp = http_get("/api/v1/tema/admin/logout", &status);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void add_user(void) {
    printf("username = "); fflush(stdout);
    char *u = read_line();
    if (!u) return;
    printf("password = "); fflush(stdout);
    char *p = read_line();
    if (!p) { free(u); return; }
    char *body = json_build_user(u, p);
    free(u); free(p);
    long status = 0;
    char *resp = http_post("/api/v1/tema/admin/users", body, &status);
    free(body);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void get_users(void) {
    long status = 0;
    char *resp = http_get("/api/v1/tema/admin/users", &status);
    if (!resp || status < 200 || status >= 300) { printf("Error\n"); free(resp); return; }
    JSON_Value *root = json_parse_value(resp);
    JSON_Array *arr = NULL;
    if (json_value_get_type(root) == JSONArray) {
        arr = json_value_get_array(root);
    } else {
        JSON_Object *o = json_value_get_object(root);
        JSON_Value *v = json_object_get_value(o, "users");
        if (v && json_value_get_type(v) == JSONArray)
            arr = json_value_get_array(v);
    }
    if (!arr) { printf("Error\n"); json_free_value(root); free(resp); return; }
    size_t n = json_array_get_count(arr);
    for (size_t i = 0; i < n; i++) {
        JSON_Object *o = json_array_get_object(arr, i);
        int id = (int)json_object_get_number(o, "id");
        const char *un = json_object_get_string(o, "username");
        const char *pw = json_object_get_string(o, "password");
        printf("#%d: %s:%s\n", id, un, pw);
    }
    json_free_value(root);
    free(resp);
}

void delete_user(void) {
    printf("username = "); fflush(stdout);
    char *u = read_line();
    if (!u) { printf("Error\n"); return; }
    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/admin/users/%s", u);
    free(u);
    long status = 0;
    char *resp = http_delete_auth(endpoint, jwt_token, &status);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void login(void) {
    printf("username = "); fflush(stdout);
    char *u = read_line();
    if (!u) return;
    printf("password = "); fflush(stdout);
    char *p = read_line();
    if (!p) { free(u); return; }
    printf("admin_username = "); fflush(stdout);
    char *a = read_line();
    if (!a) { free(u); free(p); return; }
    char *body = json_build_login_with_admin(u, p, a);
    free(u); free(p); free(a);
    long status = 0;
    char *resp = http_post("/api/v1/tema/user/login", body, &status);
    free(body);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void get_access(void) {
    long status = 0;
    char *resp = http_get("/api/v1/tema/library/access", &status);
    if (resp && status >= 200 && status < 300) {
        JSON_Value *root = json_parse_value(resp);
        if (root && json_value_get_type(root) == JSONObject) {
            JSON_Object *o = json_value_get_object(root);
            const char *t = json_object_get_string(o, "token");
            if (t) {
                free(jwt_token);
                jwt_token = strdup(t);
            }
        }
        json_free_value(root);
        printf("Success\n");
    } else {
        printf("Error\n");
    }
    free(resp);
}

void logout(void) {
    long status = 0;
    char *resp = http_get("/api/v1/tema/user/logout", &status);
    if (resp && status >= 200 && status < 300) {
        printf("Success\n");
        free(jwt_token);
        jwt_token = NULL;
    } else {
        printf("Error\n");
    }
    free(resp);
}

void get_movies(void) {
    if (!jwt_token) { printf("Error\n"); return; }
    long status = 0;
    char *resp = http_get_auth("/api/v1/tema/library/movies", jwt_token, &status);
    if (!resp || status < 200 || status >= 300) { printf("Error\n"); free(resp); return; }
    JSON_Value *root = json_parse_value(resp);
    if (!root || json_value_get_type(root) != JSONObject) { printf("Error\n"); json_free_value(root); free(resp); return; }
    JSON_Object *o = json_value_get_object(root);
    JSON_Array  *arr = json_object_get_array(o, "movies");
    if (!arr) { printf("Error\n"); json_free_value(root); free(resp); return; }
    size_t n = json_array_get_count(arr);
    if (n == 0) { printf("Success\n"); json_free_value(root); free(resp); return; }
    for (size_t i = 0; i < n; i++) {
        JSON_Object *m = json_array_get_object(arr, i);
        printf("#%d: %s\n",
               (int)json_object_get_number(m, "id"),
               json_object_get_string(m, "title"));
    }
    json_free_value(root);
    free(resp);
}

void add_movie(void) {
    printf("title = "); fflush(stdout);
    char *t = read_line(); if (!t) return;
    printf("year = "); fflush(stdout);
    char *ys = read_line(); if (!ys) { free(t); return; }
    int y = atoi(ys); free(ys);
    printf("description = "); fflush(stdout);
    char *d = read_line(); if (!d) { free(t); return; }
    printf("rating = "); fflush(stdout);
    char *rs = read_line(); if (!rs) { free(t); free(d); return; }
    double r = atof(rs); free(rs);
    char *body = json_build_movie(t, y, d, r);
    free(t); free(d);
    long status = 0;
    char *resp = http_post_auth("/api/v1/tema/library/movies", body, &status);
    free(body);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void get_movie(void) {
    printf("id = "); fflush(stdout);
    char *id = read_line(); if (!id) return;
    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/movies/%s", id);
    free(id);
    long status = 0;
    char *resp = http_get_auth(endpoint, jwt_token, &status);
    if (!resp || status < 200 || status >= 300) { printf("Error\n"); free(resp); return; }
    JSON_Value *root = json_parse_value(resp); free(resp);
    if (!root || json_value_get_type(root) != JSONObject) { printf("Error\n"); json_free_value(root); return; }
    JSON_Object *o = json_value_get_object(root);
    const char *t = json_object_get_string(o, "title");
    const char *ds= json_object_get_string(o, "description");
    const char *rs= json_object_get_string(o, "rating");
    int y = (int)json_object_get_number(o, "year");
    double r = rs ? atof(rs) : 0.0;
    if (!t || !ds) { printf("Error\n"); json_free_value(root); return; }
    printf("title: %s\nyear: %d\nrating: %.1f\ndescription: %s\n", t, y, r, ds);
    json_free_value(root);
}

void update_movie(void) {
    printf("id = "); fflush(stdout);
    char *id = read_line(); if (!id) return;
    printf("title = "); fflush(stdout);
    char *t = read_line(); if (!t) { free(id); return; }
    printf("year = "); fflush(stdout);
    char *ys = read_line(); if (!ys) { free(id); free(t); return; }
    int y = atoi(ys); free(ys);
    printf("description = "); fflush(stdout);
    char *d = read_line(); if (!d) { free(id); free(t); return; }
    printf("rating = "); fflush(stdout);
    char *rs = read_line(); if (!rs) { free(id); free(t); free(d); return; }
    double r = atof(rs); free(rs);
    char *body = json_build_movie(t, y, d, r);
    free(t); free(d);
    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/movies/%s", id);
    long status = 0;
    char *resp = http_put_auth(endpoint, body, jwt_token, &status);
    free(body); free(id);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void delete_movie(void) {
    printf("id = "); fflush(stdout);
    char *id = read_line(); if (!id) return;
    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/movies/%s", id);
    free(id);
    long status = 0;
    char *resp = http_delete_auth(endpoint, jwt_token, &status);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void get_collections(void) {
    long status = 0;
    char *resp = http_get_auth("/api/v1/tema/library/collections", jwt_token, &status);
    if (!resp || status != 200) { printf("Error\n"); free(resp); return; }
    JSON_Value *root = json_parse_value(resp); free(resp);
    if (!root || json_value_get_type(root) != JSONObject) { printf("Error\n"); json_free_value(root); return; }
    JSON_Array *arr = json_object_get_array(json_value_get_object(root), "collections");
    if (!arr) { printf("Error\n"); json_free_value(root); return; }
    size_t n = json_array_get_count(arr);
    printf("Collections count: %zu\n", n);
    for (size_t i = 0; i < n; i++) {
        JSON_Object *o = json_array_get_object(arr, i);
        printf("#%d %s (owner: %s)\n",
               (int)json_object_get_number(o, "id"),
               json_object_get_string(o, "title"),
               json_object_get_string(o, "owner"));
    }
    json_free_value(root);
}

void add_collection(void) {
    printf("title = "); fflush(stdout);
    char *t = read_line(); if (!t) return;
    char body[1024];
    snprintf(body, sizeof(body), "{\"title\":\"%s\"}", t);
    long status = 0;
    char *resp = http_post_auth("/api/v1/tema/library/collections", body, &status);
    if (!resp || status != 201) { printf("Error\n"); free(resp); free(t); return; }
    JSON_Value *root = json_parse_string(resp); free(resp);
    if (!root) { printf("Error\n"); free(t); return; }
    int cid = (int)json_object_get_number(json_value_get_object(root), "id");
    json_free_value(root);
    printf("num_movies = "); fflush(stdout);
    int m; if (scanf("%d%*c", &m) != 1 || m < 0) { printf("Error\n"); free(t); return; }
    int *ids = malloc(m * sizeof(int));
    for (int i = 0; i < m; i++) {
        printf("movie_id[%d] = ", i); fflush(stdout);
        if (scanf("%d%*c", &ids[i]) != 1) { printf("Error\n"); free(ids); free(t); return; }
    }
    for (int i = 0; i < m; i++) {
        char ep[256];
        snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%d/movies", cid);
        JSON_Value *rv = json_value_init_object();
        json_object_set_number(json_value_get_object(rv), "id", ids[i]);
        char *b = json_serialize_to_string(rv);
        json_value_free(rv);
        long st = 0;
        char *r = http_post_auth(ep, b, &st);
        free(b);
        if (!r || st < 200 || st >= 300) { printf("Error\n"); free(r); free(ids); free(t); return; }
        free(r);
    }
    free(ids); free(t);
}

void add_movie_to_collection(void) {
    printf("collection_id = "); fflush(stdout);
    char *c = read_line(); if (!c) { printf("Error\n"); return; }
    printf("movie_id = "); fflush(stdout);
    char *m = read_line(); if (!m) { free(c); printf("Error\n"); return; }
    char ep[256];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%s/movies", c);
    JSON_Value *rv = json_value_init_object();
    json_object_set_number(json_value_get_object(rv), "id", atoi(m));
    char *b = json_serialize_to_string(rv);
    json_value_free(rv);
    long st = 0;
    char *r = http_post_auth(ep, b, &st);
    free(b); free(c); free(m);
    if (!(r && st >= 200 && st < 300)) printf("Error\n");
    free(r);
}

void get_collection(void) {
    printf("id = "); fflush(stdout);
    char *id = read_line(); if (!id) { printf("Error\n"); return; }
    char ep[256];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%s", id);
    free(id);
    long status = 0;
    char *resp = http_get_auth(ep, jwt_token, &status);
    if (!resp || status < 200 || status >= 300) { printf("Error\n"); free(resp); return; }
    JSON_Value *root = json_parse_value(resp); free(resp);
    if (!root || json_value_get_type(root) != JSONObject) { printf("Error\n"); json_free_value(root); return; }
    JSON_Object *o = json_value_get_object(root);
    printf("title: %s\n", json_object_get_string(o, "title"));
    printf("owner: %s\n", json_object_get_string(o, "owner"));
    JSON_Array *arr = json_object_get_array(o, "movies");
    for (size_t i = 0; arr && i < json_array_get_count(arr); i++) {
        JSON_Object *m = json_array_get_object(arr, i);
        printf("#%d: %s\n",
               (int)json_object_get_number(m, "id"),
               json_object_get_string(m, "title"));
    }
    json_free_value(root);
}

void delete_collection(void) {
    printf("id = "); fflush(stdout);
    char *id = read_line(); if (!id) { printf("Error\n"); return; }
    char ep[256];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%s", id);
    free(id);
    long status = 0;
    char *resp = http_delete_auth(ep, jwt_token, &status);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void delete_movie_from_collection(void) {
    printf("collection_id = "); fflush(stdout);
    char *c = read_line(); if (!c) { printf("Error\n"); return; }
    printf("movie_id = "); fflush(stdout);
    char *m = read_line(); if (!m) { free(c); printf("Error\n"); return; }
    char ep[256];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%s/movies/%s", c, m);
    free(c); free(m);
    long status = 0;
    char *resp = http_delete_auth(ep, jwt_token, &status);
    if (resp && status >= 200 && status < 300) printf("Success\n");
    else printf("Error\n");
    free(resp);
}

void cmd_exit(void) {
    running = false;
}

int main(void) {
    char cmd[64];
    while (running && scanf("%63s", cmd) == 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        if      (strcmp(cmd, "login_admin") == 0) login_admin();
        else if (strcmp(cmd, "logout_admin")==0) logout_admin();
        else if (strcmp(cmd, "add_user")    ==0) add_user();
        else if (strcmp(cmd, "get_users")   ==0) get_users();
        else if (strcmp(cmd, "delete_user") ==0) delete_user();
        else if (strcmp(cmd, "login")       ==0) login();
        else if (strcmp(cmd, "get_access")  ==0) get_access();
        else if (strcmp(cmd, "logout")      ==0) logout();
        else if (strcmp(cmd, "get_movies")  ==0) get_movies();
        else if (strcmp(cmd, "add_movie")   ==0) add_movie();
        else if (strcmp(cmd, "get_movie")   ==0) get_movie();
        else if (strcmp(cmd, "update_movie")==0) update_movie();
        else if (strcmp(cmd, "delete_movie")==0) delete_movie();
        else if (strcmp(cmd, "get_collections")==0) get_collections();
        else if (strcmp(cmd, "add_collection")==0) add_collection();
        else if (strcmp(cmd, "add_movie_to_collection")==0) add_movie_to_collection();
        else if (strcmp(cmd, "get_collection")==0) get_collection();
        else if (strcmp(cmd, "delete_collection")==0) delete_collection();
        else if (strcmp(cmd, "delete_movie_from_collection")==0) delete_movie_from_collection();
        else if (strcmp(cmd, "exit")        ==0) cmd_exit();
        else printf("Error: Unknown command\n");
    }
    return 0;
}
