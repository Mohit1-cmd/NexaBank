#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "records.h"

// ========== MESSAGE TYPES ==========

// Authentication & Session
#define MSG_LOGIN               1
#define MSG_LOGOUT              2
#define MSG_CHANGE_PASSWORD     8

// Customer Operations
#define MSG_VIEW_BALANCE        3
#define MSG_DEPOSIT             4
#define MSG_WITHDRAW            5
#define MSG_TRANSFER            6     
#define MSG_APPLY_LOAN          7     
#define MSG_VIEW_TRANSACTIONS   9
#define MSG_ADD_FEEDBACK        10
#define MSG_VIEW_MY_LOANS       33    
#define MSG_VIEW_ACCOUNT_DETAILS 34   

// Employee Operations
#define MSG_ADD_CUSTOMER        11
#define MSG_MODIFY_CUSTOMER     20
#define MSG_VIEW_ASSIGNED_LOANS 14
#define MSG_PROCESS_LOAN        13
#define MSG_VIEW_CUSTOMER_TRANSACTIONS 15
#define MSG_LIST_CUSTOMERS      24

// Manager Operations
#define MSG_ASSIGN_LOAN         12
#define MSG_ACTIVATE_ACCOUNT    16
#define MSG_DEACTIVATE_ACCOUNT  17
#define MSG_VIEW_CUSTOMER_ACCOUNTS 27
#define MSG_VIEW_PENDING_LOANS  28
#define MSG_VIEW_ALL_LOANS      29
#define MSG_VIEW_ALL_FEEDBACK   30
#define MSG_MARK_FEEDBACK_REVIEWED 31

// Administrator Operations
#define MSG_ADD_EMPLOYEE        18
#define MSG_MODIFY_EMPLOYEE     21
#define MSG_LIST_EMPLOYEES      25
#define MSG_MANAGE_ROLES        22
#define MSG_LIST_ALL_USERS      26
#define MSG_FORCE_LOGOUT_USER   32

// Utility
#define MSG_SEARCH_ACCOUNT_BY_USERNAME 35

// ========== RESPONSE STATUS CODES ==========

#define RESP_SUCCESS        200
#define RESP_FAILURE        400
#define RESP_UNAUTHORIZED   401
#define RESP_NOT_FOUND      404
#define RESP_CONFLICT       409

// ========== PROTOCOL STRUCTURES ==========

typedef struct {
    int type;
    int user_id;
    int session_id;
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int target_id;          
    double amount;          
    char data[1024];        
} Message;

typedef struct {
    int status;
    char message[512];
    double balance;
    int count;
    char data[2048];
} Response;

// ========== PROTOCOL FUNCTIONS ==========

int send_message(int sockfd, Message *msg);
int receive_message(int sockfd, Message *msg);
int send_response(int sockfd, Response *resp);
int receive_response(int sockfd, Response *resp);

#endif
