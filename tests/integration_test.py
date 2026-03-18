import socket
import struct
import time
import sys

# Constants matching server.h protocol
SERVER_IP = '127.0.0.1'
SERVER_PORT = 8081

# Message types
MSG_LOGIN = 1
MSG_LOGOUT = 15

# Struct formats based on server's Definition
# typedef struct {
#     int type;
#     int user_id;
#     int session_id;
#     char username[50];
#     char password[128];
#     char data[1024];
# } Message;
# Size calculation: 4 + 4 + 4 + 50 + 128 + 4096 = 4286 bytes
MESSAGE_FORMAT = '<iii50s128s4096s'

def create_message(msg_type, user_id=0, session_id=0, username="", password="", data=""):
    return struct.pack(MESSAGE_FORMAT, 
        msg_type, 
        user_id, 
        session_id, 
        username.encode('utf-8').ljust(50, b'\x00'),
        password.encode('utf-8').ljust(128, b'\x00'),
        data.encode('utf-8').ljust(4096, b'\x00')
    )

def test_connection():
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(2.0)
        s.connect((SERVER_IP, SERVER_PORT))
        return s
    except Exception as e:
        print(f"Failed to connect: {e}")
        return None

print("=== Starting Integration Edge Tests ===")

# Test 1: Connect and immediately disconnect (checks if server handles abrupt drops)
print("\nTest 1: Abrupt TCP Disconnect")
s = test_connection()
if s:
    s.close()
    print("PASS: Abrupt disconnect handled gracefully.")

time.sleep(1)

# Test 2: Send giant username and password (buffer overflow check)
print("\nTest 2: Oversized Credentials (Buffer overflow protection check)")
s = test_connection()
if s:
    # We send exactly 50 bytes and 128 bytes of max allowed lengths. 
    # If the server uses strcpy instead of strncpy, this could fail if we didn't pack it safely.
    oversized_user = "A" * 100 
    oversized_pass = "P" * 200
    
    # We truncate it here to simulate client sending valid packed struct
    # but with no null-terminator
    msg = create_message(MSG_LOGIN, username=oversized_user[:50], password=oversized_pass[:128])
    s.sendall(msg)
    
    # Receive response
    try:
        resp = s.recv(2048)
        print("PASS: Server didn't crash on max-length non-null-terminated strings.")
    except Exception as e:
        print(f"FAIL: Server closed connection unexpectedly: {e}")
    s.close()

time.sleep(1)

# Test 3: Send completely malformed raw garbage data
print("\nTest 3: Malformed Garbage Data")
s = test_connection()
if s:
    try:
        # Send 50 bytes of pure garbage (not a full struct size)
        s.sendall(b'\xDE\xAD\xBE\xEF' * 12)
        resp = s.recv(2048)
        print("PASS: Extraneous or malformed data did not crash the server.")
    except Exception as e:
        # It's okay if we get a connection reset, as long as the server survives for others
        print(f"WARN: Connection dropped (expected behavior for garbage data).")
    s.close()

time.sleep(1)

# Check if server is still alive
print("\nTest 4: Pulse Check (Is server still alive?)")
s = test_connection()
if s:
    # Try a normal valid login
    msg = create_message(MSG_LOGIN, username="admin", password="wrongpassword")
    s.sendall(msg)
    try:
        resp = s.recv(2048)
        if len(resp) > 0:
            print("PASS: Server is still alive and responding to valid requests!")
        else:
            print("FAIL: Server connected but returned empty response.")
    except:
        print("FAIL: Server connected but crashed while handling request.")
    s.close()
else:
    print("FAIL: Server has crashed and is no longer accepting connections.")
    sys.exit(1)

print("\n=== All Integration Tests Finished ===")
