#ifndef AUDIT_H
#define AUDIT_H

void audit_log(int user_id, const char *action, const char *details);

#endif
