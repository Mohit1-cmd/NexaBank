#ifndef AUTH_H
#define AUTH_H

#include "records.h"

int authenticate_user(const char *username, const char *password, User *user);
int create_user(User *user);
int update_user(User *user);
int change_password(int user_id, const char *old_pass, const char *new_pass);
int get_user_by_id(int user_id, User *user);


#endif
