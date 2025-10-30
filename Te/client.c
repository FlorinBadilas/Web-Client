// client.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "helpers.h"
#include "requests.h"
#include "parson.h"
#include <sys/socket.h>

#define HOST "63.32.125.183"
#define PORT 8081

static char *admin_cookie = NULL;
static char *jwt_token    = NULL;
static bool running       = true;
static bool admin_logged_in = false;
static char *user_cookie = NULL;

static long parse_status(const char *response) {
    if (!response) return 0;
    char *sp = strchr(response, ' ');
    if (!sp) return 0;
    return strtol(sp + 1, NULL, 10);
}

static char *read_line(void) {
    char *line = NULL;
    size_t len = 0;
    if (getline(&line, &len, stdin) == -1) {
        free(line);
        return NULL;
    }
    if (line[strlen(line)-1] == '\n')
        line[strlen(line)-1] = '\0';
    return line;
}

void login_admin(void) {
    if (admin_logged_in) {
        printf("Error\n");
        return;
    }

    char *u = NULL, *p = NULL;
    printf("username="); fflush(stdout);
    if (!(u = read_line())) return;
    printf("password="); fflush(stdout);
    if (!(p = read_line())) { free(u); return; }

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "username", u);
    json_object_set_string(o, "password", p);
    char *body = json_serialize_to_string(root);
    json_value_free(root);
    free(u); free(p);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_post_request(HOST,
                                     "/api/v1/tema/admin/login",
                                     "application/json",
                                     (char*[]){ body }, 1,
                                     NULL, 0);
    free(body);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    char *status_line = strstr(resp, "HTTP/1.1 ");
    int status = status_line ? atoi(status_line + 9) : 0;

    if (status >= 200 && status < 300) {
        char *hdr = strstr(resp, "Set-Cookie:");
        if (hdr) {
            hdr += strlen("Set-Cookie:");
            while (*hdr == ' ') hdr++;
            char *e = strstr(hdr, "\r\n");
            if (e) {
                free(admin_cookie);
                admin_cookie = strndup(hdr, e - hdr);
            }
        }
        admin_logged_in = true;    
        printf("Success\n");
    } else {
        printf("Error\n");
    }

    free(resp);
}


void logout_admin(void) {
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_get_request(HOST,
                                    "/api/v1/tema/admin/logout",
                                    NULL,
                                    &admin_cookie, admin_cookie != NULL);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (resp) free(resp);

    free(admin_cookie);
    admin_cookie = NULL;
    admin_logged_in = false;
}

void add_user(void) {
    char *u, *p;
    printf("username="); fflush(stdout);
    if (!(u = read_line())) return;
    printf("password="); fflush(stdout);
    if (!(p = read_line())) { free(u); return; }

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "username", u);
    json_object_set_string(o, "password", p);
    char *body = json_serialize_to_string(root);
    json_value_free(root);
    free(u); free(p);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_post_request(
        HOST, "/api/v1/tema/admin/users",
        "application/json", (char*[]){ body }, 1,
        &admin_cookie, admin_cookie != NULL
    );
    free(body);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) return;

    long status = parse_status(resp);
    if (status < 200 || status >= 300) {
        printf("Error\n");
    }
    free(resp);
}


void get_users(void) {
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_get_request(HOST,
                                    "/api/v1/tema/admin/users",
                                    NULL,
                                    &admin_cookie, admin_cookie != NULL);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) return;

    char *json = basic_extract_json_response(resp);

    JSON_Value *root = json_parse_string(json);
    if (!root) { free(resp); return; }

    JSON_Object *o = json_value_get_object(root);
    JSON_Array  *arr = json_object_get_array(o, "users");
    size_t n = json_array_get_count(arr);

    for (size_t i = 0; i < n; i++) {
        JSON_Object *u = json_array_get_object(arr, i);
        printf("#%d: %s:%s\n",
               (int)json_object_get_number(u, "id"),
               json_object_get_string(u, "username"),
               json_object_get_string(u, "password"));
    }

    json_value_free(root);
    free(resp); 
}



void delete_user(void) {
    if(admin_cookie == NULL) {
        printf("Error\n");
        return;
    }
    char *u;
    printf("username="); fflush(stdout);
    if (!(u = read_line())) return;
    char endpoint[128];
    snprintf(endpoint, sizeof(endpoint),
             "/api/v1/tema/admin/users/%s", u);
    free(u);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_delete_request(HOST,
                                       endpoint,
                                       
                                       &admin_cookie, admin_cookie != NULL);
    send_to_server(sock, req);
    free(req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    free(resp);
}

void login(void) {
    char *u = NULL, *p = NULL, *a = NULL;

    printf("username="); fflush(stdout);
    if (!(u = read_line())) return;
    printf("password="); fflush(stdout);
    if (!(p = read_line())) { free(u); return; }
    printf("admin_username="); fflush(stdout);
    if (!(a = read_line())) { free(u); free(p); return; }

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "username", u);
    json_object_set_string(o, "password", p);
    json_object_set_string(o, "admin_username", a);
    char *body = json_serialize_to_string(root);
    json_value_free(root);
    free(u); free(p); free(a);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_post_request(
        HOST,
        "/api/v1/tema/user/login",
        "application/json",
        (char*[]){ body }, 1,
        NULL, 0
    );
    free(body);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    if (strstr(resp, "HTTP/1.1 2")) {
        char *hdr = strstr(resp, "Set-Cookie:");
        if (hdr) {
            hdr += strlen("Set-Cookie:");
            while (*hdr == ' ') hdr++;
            char *e = strstr(hdr, "\r\n");
            if (e) {
                extern char *user_cookie;     
                free(user_cookie);
                user_cookie = strndup(hdr, e - hdr);
            }
        }
        printf("Success\n");
    } else {
        printf("Error\n");
    }

    free(resp);
}


void get_access(void) {
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);

    char *req = compute_get_request(
        HOST,
        "/api/v1/tema/library/access",
        NULL,
        &user_cookie, user_cookie != NULL
    );
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    char *json_part = basic_extract_json_response(resp);
    free(resp);
    JSON_Value *root = json_parse_string(json_part);
    if (json_value_get_type(root) == JSONObject) {
        JSON_Object *o = json_value_get_object(root);
        const char *t = json_object_get_string(o, "token");
        if (t) {
            free(jwt_token);
            jwt_token = strdup(t);
            printf("%s\n", jwt_token); 
            json_value_free(root);
            return;
        }
    }
    json_value_free(root);
}


void logout(void) {
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_get_request(HOST,
                                    "/api/v1/tema/user/logout",
                                    NULL,
                                    &jwt_token, jwt_token != NULL);
    send_to_server(sock, req);
    free(req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    free(jwt_token);
    jwt_token = NULL;
    free(resp);
}

void get_movies(void) {
    if (!user_cookie || !jwt_token) {
        printf("Error\n");
        return;
    }

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_get_auth_request(HOST,
                                         "/api/v1/tema/library/movies",
                                         jwt_token);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    if (status < 200 || status >= 300) {
        free(resp);
        printf("Error\n");
        return;
    }

    char *raw_json = basic_extract_json_response(resp);
    char *body     = strdup(raw_json);
    free(resp);

    JSON_Value  *root = json_parse_string(body);
    free(body);
    if (!root) {
        printf("Error\n");
        return;
    }

    JSON_Array *arr = NULL;
    if (json_value_get_type(root) == JSONArray) {
        arr = json_value_get_array(root);
    } else {
        JSON_Object *o = json_value_get_object(root);
        JSON_Value  *mv = json_object_get_value(o, "movies");
        if (mv && json_value_get_type(mv) == JSONArray) {
            arr = json_value_get_array(mv);
        }
    }
    if (!arr) {
        json_value_free(root);
        printf("Error\n");
        return;
    }

    size_t n = json_array_get_count(arr);
    printf("Success\n");
    for (size_t i = 0; i < n; i++) {
        JSON_Object *m = json_array_get_object(arr, i);
        int id = (int)json_object_get_number(m, "id");
        const char *title = json_object_get_string(m, "title");
        printf("#%d %s\n", id, title ? title : "");
    }

    json_value_free(root);
}


void add_movie(void) {
    char *t = NULL, *ys = NULL, *d = NULL, *rs = NULL;
    printf("title="); fflush(stdout);
    if (!(t = read_line())) return;
    printf("year="); fflush(stdout);
    if (!(ys = read_line())) { free(t); return; }
    printf("description="); fflush(stdout);
    if (!(d = read_line())) { free(t); free(ys); return; }
    printf("rating="); fflush(stdout);
    if (!(rs = read_line())) { free(t); free(ys); free(d); return; }

    int y = atoi(ys);    free(ys);
    double r = atof(rs); free(rs);

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "title", t);
    json_object_set_number(o, "year", y);
    json_object_set_string(o, "description", d);
    json_object_set_number(o, "rating", r);
    char *body = json_serialize_to_string(root);
    json_value_free(root);
    free(t); free(d);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    size_t body_len = strlen(body);
    char req[2048];
    snprintf(req, sizeof(req),
        "POST /api/v1/tema/library/movies HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        HOST, jwt_token, body_len, body);
    send_to_server(sock, req);
    free(body);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) return;
    long status = parse_status(resp);
    free(resp);

    if (status < 200 || status >= 300) {
        printf("Error\n");
        return;
    }
    printf("Success\n");
}


void get_movie(void) {
    if (!jwt_token) {
        printf("Error\n");
        return;
    }

    printf("id="); fflush(stdout);
    char *id = read_line();
    if (!id) return;

    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint),
             "/api/v1/tema/library/movies/%s", id);
    free(id);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Error\n");
        return;
    }

    char *req = compute_get_auth_request(HOST, endpoint, jwt_token);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    if (status < 200 || status >= 300) {
        free(resp);
        printf("Error\n");
        return;
    }

    char *json_part = basic_extract_json_response(resp);
    char *body = strdup(json_part);
    free(resp);
    if (!body) {
        printf("Error\n");
        return;
    }

    JSON_Value *root = json_parse_string(body);
    free(body);
    if (!root || json_value_get_type(root) != JSONObject) {
        if (root) json_value_free(root);
        printf("Error\n");
        return;
    }

    JSON_Object *o = json_value_get_object(root);
    const char *title = json_object_get_string(o, "title");
    if (!title) {
        json_value_free(root);
        printf("Error\n");
        return;
    }

    int         year  = (int)json_object_get_number(o, "year");
    const char *desc  = json_object_get_string(o, "description");

    JSON_Value *rv = json_object_get_value(o, "rating");
    double rating;
    if (rv && json_value_get_type(rv) == JSONString) {
        rating = atof(json_object_get_string(o, "rating"));
    } else {
        rating = json_object_get_number(o, "rating");
    }

    printf("title: %s\nyear: %d\ndescription: %s\nrating: %.1f\n",
           title,
           year,
           desc   ? desc   : "",
           rating);

    json_value_free(root);
}

void update_movie(void) {
    if (!jwt_token) {
        printf("Error\n");
        return;
    }

    printf("id="); fflush(stdout);
    char *id = read_line();
    if (!id) {
        printf("Error\n");
        return;
    }

    printf("title="); fflush(stdout);
    char *t = read_line();
    if (!t) { free(id); printf("Error\n"); return; }

    printf("year="); fflush(stdout);
    char *ys = read_line();
    if (!ys) { free(id); free(t); printf("Error\n"); return; }

    printf("description="); fflush(stdout);
    char *d = read_line();
    if (!d) { free(id); free(t); free(ys); printf("Error\n"); return; }

    printf("rating="); fflush(stdout);
    char *rs = read_line();
    if (!rs) { free(id); free(t); free(ys); free(d); printf("Error\n"); return; }

    int    y = atoi(ys);
    double r = atof(rs);
    free(ys); free(rs);

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "title",       t);
    json_object_set_number(o, "year",        y);
    json_object_set_string(o, "description", d);
    json_object_set_number(o, "rating",      r);
    char *body = json_serialize_to_string(root);
    json_value_free(root);
    free(t); free(d);

    char ep[128];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/movies/%s", id);
    free(id);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        free(body);
        printf("Error\n");
        return;
    }
    size_t body_len = strlen(body);
    char req[1024 + body_len];
    snprintf(req, sizeof(req),
        "PUT %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        ep, HOST, jwt_token, body_len, body);
    send_to_server(sock, req);
    free(body);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }
    long status = parse_status(resp);
    free(resp);
    if (status < 200 || status >= 300) {
        printf("Error\n");
        return;
    }

    printf("Success\n");
}



void delete_movie(void) {
    if (!jwt_token) {
        printf("Error\n");
        return;
    }

    printf("id="); fflush(stdout);
    char *id = read_line();
    if (!id) {
        printf("Error\n");
        return;
    }

    char ep[128];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/movies/%s", id);
    free(id);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Error\n");
        return;
    }

    char req[512];
    snprintf(req, sizeof(req),
        "DELETE %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "\r\n",
        ep, HOST, jwt_token);
    send_to_server(sock, req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    free(resp);
    if (status < 200 || status >= 300) {
        printf("Error\n");
        return;
    }

    printf("Success\n");
}


void get_collections(void) {
    if (!user_cookie || !jwt_token) {
        printf("Error\n");
        return;
    }

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Error\n");
        return;
    }

    char *req = compute_get_auth_request(
        HOST,
        "/api/v1/tema/library/collections",
        jwt_token
    );
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    if (status < 200 || status >= 300) {
        free(resp);
        printf("Error\n");
        return;
    }

    char *json_part = basic_extract_json_response(resp);
    char *body = strdup(json_part);
    free(resp);
    if (!body) {
        printf("Error\n");
        return;
    }

    JSON_Value *root = json_parse_string(body);
    free(body);
    if (!root) {
        printf("Error\n");
        return;
    }

    JSON_Array *arr = NULL;
    JSON_Value_Type type = json_value_get_type(root);
    if (type == JSONArray) {
        arr = json_value_get_array(root);
    } else if (type == JSONObject) {
        JSON_Object *o = json_value_get_object(root);
        JSON_Value  *cv = json_object_get_value(o, "collections");
        if (cv && json_value_get_type(cv) == JSONArray) {
            arr = json_value_get_array(cv);
        }
    }

    if (!arr) {
        json_value_free(root);
        printf("Error\n");
        return;
    }

    size_t n = json_array_get_count(arr);
    printf("Success\n");
    for (size_t i = 0; i < n; i++) {
        JSON_Object *col = json_array_get_object(arr, i);
        int    cid    = (int)json_object_get_number(col, "id");
        const char *title = json_object_get_string(col, "title");
        const char *owner = json_object_get_string(col, "owner");
        printf("#%d %s %s\n",
               cid,
               title ? title : "",
               owner ? owner : "");

        JSON_Array *movies = json_object_get_array(col, "movies");
        if (movies) {
            size_t mcount = json_array_get_count(movies);
            for (size_t j = 0; j < mcount; j++) {
                JSON_Object *m = json_array_get_object(movies, j);
                int mid = (int)json_object_get_number(m, "id");
                const char *mtitle = json_object_get_string(m, "title");
                printf("-%d %s\n",
                       mid,
                       mtitle ? mtitle : "");
            }
        }
    }

    json_value_free(root);
}

static void add_movie_collection(int coll_id, int movie_id) {
    JSON_Value  *mv_root = json_value_init_object();
    JSON_Object *mv_obj  = json_value_get_object(mv_root);
    json_object_set_number(mv_obj, "id", movie_id);
    char *mv_body = json_serialize_to_string(mv_root);
    json_value_free(mv_root);

    size_t mv_len = strlen(mv_body);
    char req[512];
    snprintf(req, sizeof(req),
        "POST /api/v1/tema/library/collections/%d/movies HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        coll_id, HOST, jwt_token, mv_len, mv_body);
    free(mv_body);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return;               
    send_to_server(sock, req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (resp) free(resp);             
}

void add_collection(void) {
    if (!jwt_token) {
        printf("Error\n");
        return;
    }

    printf("title="); fflush(stdout);
    char *title = read_line();
    if (!title || title[0] == '\0') {
        free(title);
        printf("Error\n");
        return;
    }

    printf("num_movies="); fflush(stdout);
    char *ns = read_line();
    if (!ns || ns[0] == '\0') {
        free(title);
        free(ns);
        printf("Error\n");
        return;
    }
    int num = atoi(ns);
    free(ns);
    if (num < 0) {
        free(title);
        printf("Error\n");
        return;
    }

    int *ids = calloc(num, sizeof(int));
    if (num > 0 && !ids) {
        free(title);
        printf("Error\n");
        return;
    }
    for (int i = 0; i < num; i++) {
        printf("movie_id[%d]=", i); fflush(stdout);
        char *s = read_line();
        if (!s || s[0] == '\0') {
            free(title);
            free(ids);
            free(s);
            printf("Error\n");
            return;
        }
        ids[i] = atoi(s);
        free(s);
    }

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_string(o, "title", title);
    free(title);

    char *body = json_serialize_to_string(root);
    json_value_free(root);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        free(body);
        free(ids);
        printf("Error\n");
        return;
    }

    size_t body_len = strlen(body);
    char req[2048];
    snprintf(req, sizeof(req),
        "POST /api/v1/tema/library/collections HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        HOST, jwt_token, body_len, body);
    free(body);

    send_to_server(sock, req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        free(ids);
        printf("Error\n");
        return;
    }

    char *json_part = basic_extract_json_response(resp);
    char *resp_body = strdup(json_part);
    free(resp);

    JSON_Value *resp_root = json_parse_string(resp_body);
    free(resp_body);
    if (!resp_root || json_value_get_type(resp_root) != JSONObject) {
        free(ids);
        if (resp_root) json_value_free(resp_root);
        printf("Error\n");
        return;
    }
    int coll_id = (int)json_object_get_number(json_value_get_object(resp_root), "id");
    json_value_free(resp_root);

    if (coll_id <= 0) {
        free(ids);
        printf("Error\n");
        return;
    }

    for (int i = 0; i < num; i++) {
        add_movie_collection(coll_id, ids[i]);
    }
    free(ids);

    printf("Success\n");
}


void get_collection(void) {

    printf("id="); fflush(stdout);
    char *id = read_line();
    if (!id) return;

    char endpoint[128];
    snprintf(endpoint, sizeof(endpoint),
             "/api/v1/tema/library/collections/%s", id);
    free(id);

    if (!user_cookie || !jwt_token) {
        printf("Error\n");
        return;
    }

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *req = compute_get_auth_request(HOST, endpoint, jwt_token);
    send_to_server(sock, req);
    free(req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    if (status < 200 || status >= 300) {
        free(resp);
        printf("Error\n");
        return;
    }

    char *json_part = basic_extract_json_response(resp);
    char *body = strdup(json_part);
    free(resp);

    JSON_Value *root = json_parse_string(body);
    free(body);
    if (!root || json_value_get_type(root) != JSONObject) {
        if (root) json_value_free(root);
        printf("Error\n");
        return;
    }
    JSON_Object *o = json_value_get_object(root);

    int cid   = (int)json_object_get_number(o, "id");
    const char *title = json_object_get_string(o, "title");
    const char *owner = json_object_get_string(o, "owner");
    JSON_Array *movies = json_object_get_array(o, "movies");

    printf("Success\n");
    printf("id: %d\n", cid);
    printf("title: %s\n", title   ? title   : "");
    printf("owner: %s\n", owner   ? owner   : "");

    if (movies) {
        size_t n = json_array_get_count(movies);
        for (size_t i = 0; i < n; i++) {
            JSON_Object *m = json_array_get_object(movies, i);
            int mid = (int)json_object_get_number(m, "id");
            const char *mt = json_object_get_string(m, "title");
            printf("#%d %s\n", mid, mt ? mt : "");
        }
    }

    json_value_free(root);
}


void add_movie_to_collection(void) {
    printf("collection_id="); fflush(stdout);
    char *cs = read_line();
    if (!cs) return;
    int coll_id = atoi(cs);
    free(cs);

    printf("movie_id="); fflush(stdout);
    char *ms = read_line();
    if (!ms) return;
    int movie_id = atoi(ms);
    free(ms);

    JSON_Value *root = json_value_init_object();
    JSON_Object *o = json_value_get_object(root);
    json_object_set_number(o, "id", movie_id);
    char *body = json_serialize_to_string(root);
    json_value_free(root);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        free(body);
        printf("Error\n");
        return;
    }
    size_t body_len = strlen(body);
    char req[512];
    snprintf(req, sizeof(req),
        "POST /api/v1/tema/library/collections/%d/movies HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        coll_id, HOST, jwt_token, body_len, body);
    free(body);

    send_to_server(sock, req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    free(resp);
}

void delete_collection(void) {

    char *id = NULL;
    printf("id="); fflush(stdout);
    if (!(id = read_line())) return;

    char ep[128];
    snprintf(ep, sizeof(ep), "/api/v1/tema/library/collections/%s", id);

    if (!jwt_token) {
        free(id);
        printf("Error\n");
        return;
    }

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        free(id);
        printf("Error\n");
        return;
    }

    char req[512];
    snprintf(req, sizeof(req),
        "DELETE %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "\r\n",
        ep, HOST, jwt_token);

    send_to_server(sock, req);

    char *resp = receive_from_server(sock);
    close_connection(sock);
    free(id);

    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    free(resp);
    if (status >= 200 && status < 300) {
        printf("Success\n");
    } else {
        printf("Error\n");
    }
}

void delete_movie_from_collection(void) {
    printf("collection_id="); fflush(stdout);
    char *cs = read_line();
    if (!cs) return;
    int coll_id = atoi(cs);
    free(cs);

    printf("movie_id="); fflush(stdout);
    char *ms = read_line();
    if (!ms) return;
    int movie_id = atoi(ms);
    free(ms);

    char endpoint[128];
    snprintf(endpoint, sizeof(endpoint),
             "/api/v1/tema/library/collections/%d/movies/%d",
             coll_id, movie_id);

    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Error\n");
        return;
    }

    char req[512];
    snprintf(req, sizeof(req),
        "DELETE %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "\r\n",
        endpoint, HOST, jwt_token);

    send_to_server(sock, req);
    char *resp = receive_from_server(sock);
    close_connection(sock);
    if (!resp) {
        printf("Error\n");
        return;
    }

    long status = parse_status(resp);
    free(resp);

    if (status >= 200 && status < 300) {
        printf("Success\n");
    } else {
        printf("Error\n");
    }
}


void cmd_exit(void) {
    running = false;
}

int main(void) {
    char cmd[32];
    while (running && scanf("%31s", cmd) == 1) {
        int c; while ((c=getchar())!='\n' && c!=EOF);

        if      (!strcmp(cmd, "login_admin"))    login_admin();
        else if (!strcmp(cmd, "logout_admin"))   logout_admin();
        else if (!strcmp(cmd, "add_user"))       add_user();
        else if (!strcmp(cmd, "get_users"))      get_users();
        else if (!strcmp(cmd, "delete_user"))    delete_user();
        else if (!strcmp(cmd, "login"))          login();
        else if (!strcmp(cmd, "get_access"))     get_access();
        else if (!strcmp(cmd, "logout"))         logout();
        else if (!strcmp(cmd, "get_movies"))     get_movies();
        else if (!strcmp(cmd, "add_movie"))      add_movie();
        else if (!strcmp(cmd, "get_movie"))      get_movie();
        else if (!strcmp(cmd, "update_movie"))   update_movie();
        else if (!strcmp(cmd, "delete_movie"))   delete_movie();
        else if (!strcmp(cmd, "get_collections")) get_collections();
        else if (!strcmp(cmd, "add_collection"))  add_collection();
        else if (!strcmp(cmd, "add_movie_to_collection")) add_movie_to_collection();
        else if (!strcmp(cmd, "get_collection")) get_collection();
        else if (!strcmp(cmd, "delete_collection")) delete_collection();
        else if (!strcmp(cmd, "delete_movie_from_collection")) delete_movie_from_collection();
        else if (!strcmp(cmd, "exit"))           cmd_exit();
        else printf("Error: Unknown command\n");
    }
    return 0;
}
