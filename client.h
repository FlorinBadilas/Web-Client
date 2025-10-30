#ifndef CLIENT_H
#define CLIENT_H

void cmd_login_admin     (void);
void cmd_logout_admin    (void);
void cmd_add_user        (void);
void cmd_get_users       (void);
void cmd_delete_user     (void);
void cmd_delete_all_users(void);
void cmd_login           (void);
void cmd_get_access      (void);
void cmd_logout          (void);
void cmd_get_movies      (void);
void cmd_add_movie       (void);
void cmd_get_movie       (void);
void cmd_update_movie    (void);
void cmd_delete_movie    (void);
void cmd_delete_all_movies(void);
void cmd_get_collections (void);
void cmd_add_collection  (void);
void cmd_get_collection  (void);
void cmd_delete_collection(void);
void cmd_add_movie_to_collection(void);
void cmd_delete_movie_from_collection(void);
void cmd_exit            (void);

#endif
