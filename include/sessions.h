#ifndef SESSIONS_H
#define SESSIONS_H

#include "records.h"

#define SESSION_TIMEOUT 1800  // 30 minutes in seconds

int create_session(int user_id, const char *ip_address, Session *session);
int validate_session(int session_id, int user_id);
int destroy_session(int session_id);
int update_session_activity(int session_id);
void cleanup_all_sessions();

#endif
