# NexaBank — Secure Banking Portal

A multi-client banking platform built from scratch in C, using a persistent MySQL backend and a custom binary TCP protocol. Designed to handle concurrent users through POSIX process forking, with distinct portals for Administrators, Managers, Staff, and Customers.

---

## Features at a Glance

| Category | Details |
|---|---|
| **Persistence** | MySQL database — all data survives server restarts |
| **Concurrency** | `fork()` per client connection — true multi-process architecture |
| **Networking** | Raw POSIX TCP sockets with a custom binary message protocol |
| **Roles** | Admin · Manager · Employee · Customer — each with scoped access |
| **Transactions** | Deposit, Withdraw, Transfer — fully logged with audit trail |
| **Loans** | Apply → Assign → Approve/Reject with account auto-credit |
| **Sessions** | Token-based sessions with 30-minute inactivity timeout |
| **Audit Logs** | Every privileged action is recorded to the `audit_logs` table |
| **Feedback** | Customers submit feedback; Managers mark it reviewed |
| **Input Validation** | Client-side + server-side guards on all monetary inputs |

---

## Tech Stack

- **Language** — C (C99), compiled with GCC/Clang
- **Database** — MySQL 8.x via the MySQL C API (`libmysqlclient`)
- **Networking** — POSIX Sockets (TCP/IP), `fork()` for concurrency
- **Build** — GNU Make with explicit Homebrew library paths
- **OS** — macOS (Homebrew-based dependencies)
- **Dependencies** — OpenSSL (`libssl`, `libcrypto`), `libz`, `libresolv`

---

## Project Structure

```
.
├── src/                    # Server-side logic
│   ├── main.c              # Entry point, DB init, default admin
│   ├── server.c            # Socket setup, fork() per client
│   ├── router.c            # Message dispatcher (all handlers)
│   ├── db.c / db.h         # MySQL connection & table creation
│   ├── auth.c              # Login, registration, password change
│   ├── accounts.c          # Deposit, withdraw, transfer, balance
│   ├── ledger.c            # Transaction recording
│   ├── loans.c             # Loan lifecycle management
│   ├── sessions.c          # Session token management
│   └── audit.c             # Audit log writer
│
├── client/                 # Client-side UI
│   ├── client.c            # Entry point, login flow
│   ├── menu_admin.c        # Admin Control Panel
│   ├── menu_manager.c      # Branch Manager Desk
│   ├── menu_employee.c     # Staff Portal
│   ├── menu_customer.c     # My Account
│   ├── net.c               # TCP send/receive wrappers
│   ├── protocol.c          # Message framing
│   └── input_validation.c  # Client-side input guards
│
├── include/                # Shared headers
├── Makefile
└── README.md
```

---

## Database Schema

NexaBank uses 6 MySQL tables, auto-created on first server start:

| Table | Purpose |
|---|---|
| `users` | All user accounts with roles and status |
| `accounts` | Bank accounts linked to users |
| `transactions` | Full transaction history |
| `loans` | Loan applications with lifecycle tracking |
| `sessions` | Active session tokens with expiry |
| `audit_logs` | Privileged action audit trail |
| `feedback` | Customer-submitted feedback with review status |

---

## Prerequisites

1. **MySQL** installed via Homebrew:
   ```bash
   brew install mysql
   brew services start mysql
   ```

2. **Create the database:**
   ```bash
   mysql -u root -p -e "CREATE DATABASE banking_system;"
   ```
   > Tables are auto-created when the server starts for the first time.

---

## Build

```bash
make clean && make
```

Produces `bin/server` and `bin/client`.

---

## Running

**Terminal 1 — Start the server:**
```bash
./bin/server
```

You should see:
```
[DB] Connected to MySQL database
[DB] Tables initialized
[INFO] Default admin created
[SERVER] Listening on port 8081...
```

**Terminal 2, 3, ... — Connect clients:**
```bash
./bin/client
```

Multiple clients can connect simultaneously (each gets its own forked process).

---

## Default Login

| Role | Username | Password |
|---|---|---|
| Administrator | `admin` | `admin123` |

> Change the admin password after your first login.

---

## Role Capabilities

| Role | Capabilities |
|---|---|
| **Admin** | Onboard staff, edit any profile, reassign roles, change passwords |
| **Manager** | View all loans & accounts, delegate loans to staff, enable/suspend accounts, review feedback |
| **Employee** | Register customers, process assigned loans, view customer transaction logs |
| **Customer** | View balance, deposit/withdraw/transfer, apply for loans, view loan status, leave feedback |

---

## Verifying Data Persistence

The key proof that MySQL migration works: **data survives a server restart.**

```bash
# Stop the server, restart, and log back in — your accounts and history are intact
kill $(lsof -t -i :8081)
./bin/server
./bin/client
```

You can also inspect the database directly:
```bash
mysql -u root -p banking_system
```
```sql
SELECT * FROM users;
SELECT * FROM accounts;
SELECT * FROM transactions;
SELECT * FROM loans;
```

---

## Cleanup

Remove compiled artifacts:
```bash
make clean
```

To wipe the database entirely:
```bash
mysql -u root -p -e "DROP DATABASE banking_system; CREATE DATABASE banking_system;"
```
The server will recreate all tables and the default admin on next start.
