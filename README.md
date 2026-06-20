# Green Pass Network 🏥

> A distributed client-server Green Pass management system written in C, developed for the Computer Networks course at Università degli Studi di Napoli "Parthenope".

![C](https://img.shields.io/badge/C-ANSI-00599C?style=flat&logo=c&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Linux-FCC624?style=flat&logo=linux&logoColor=black)
![Sockets](https://img.shields.io/badge/Sockets-TCP-informational?style=flat)
![Course](https://img.shields.io/badge/Course-Reti%20di%20Calcolatori-orange?style=flat)

---

## Overview

This project implements a distributed Green Pass management service using TCP sockets in C. The system simulates the real-world Green Pass infrastructure: vaccination centers issue passes, a central server stores them, and clients can query or update their validity.

The architecture consists of five communicating processes running concurrently, coordinated through TCP connections on dedicated ports, with POSIX semaphores ensuring safe concurrent file access.

---

## Architecture

```
ClientA ──────► CentroVaccinale ──────► ServerV
                                           ▲    ▲
                                           │    │
ClientS ◄──────── ServerG ────────────────┘    │
ClientT ──────────────────────────────────────►┘
```

| Component | Port | Role |
|---|---|---|
| `CentroVaccinale` | 1024 | Vaccination center — receives health card codes from ClientA and forwards Green Passes to ServerV |
| `ServerV` | 1025 | Central storage server — stores, updates, validates, and invalidates Green Passes in a binary file |
| `ServerG` | 1026 | Gateway server — receives requests from ClientS and ClientT and forwards them to ServerV |
| `ClientA` | — | Vaccinated user — sends health card code to CentroVaccinale |
| `ClientS` | — | Checker — queries ServerG to verify if a Green Pass is valid |
| `ClientT` | — | Authority — validates (V) or invalidates (I) a Green Pass via ServerG |

---

## Application Packet

Each message is a `green_pass` struct:

```c
struct green_pass {
    char cf[21];       // health card code (20 chars)
    time_t scadenza;   // expiry timestamp
    int servizio;      // service type
};
```

Service field values:

| Value | Meaning |
|---|---|
| `-1` | Insert new Green Pass (from CentroVaccinale) |
| `0` | Query Green Pass validity (from ClientS via ServerG) |
| `1` | Validate Green Pass — renews expiry by 6 months or 2 days if from swab (from ClientT) |
| `2` | Invalidate Green Pass — sets expiry to past (from ClientT) |
| `3` | Green Pass from swab — valid 2 days only |

---

## Concurrency & Synchronization

- Each server uses `fork()` to handle multiple clients concurrently — one child process per connection
- `ServerV` uses a **POSIX named semaphore** (`sem_open`, `sem_wait`, `sem_post`) to prevent race conditions on the shared binary file
- Green Passes are stored as raw binary structs in a flat file, accessed with `fseek` and `fread/fwrite`

---

## Build & Run

### Compile

```bash
gcc -c -o wrapper.o wrapper.c
gcc -o ClientA clientA.c wrapper.o
gcc -o CentroVaccinale centroVaccinale.c wrapper.o
gcc -pthread -o ServerV serverV.c wrapper.o
gcc -o ServerG serverG.c wrapper.o
gcc -o ClientS clientS.c wrapper.o
gcc -o ClientT clientT.c wrapper.o
```

### Run (in separate terminals)

```bash
# 1. Start ServerV
./ServerV

# 2. Start CentroVaccinale
./CentroVaccinale <ServerV_IP>

# 3. Start ServerG
./ServerG <ServerV_IP>

# 4. Register a vaccination
./ClientA <CentroVaccinale_IP> <health_card_code>

# 5. Check Green Pass validity
./ClientS <ServerG_IP> <health_card_code>

# 6. Validate or invalidate a Green Pass
./ClientT <ServerG_IP> <health_card_code> V   # validate
./ClientT <ServerG_IP> <health_card_code> I   # invalidate
```

> Run all processes on the same machine using `127.0.0.1` as IP address for local testing.

---

## Project Structure

```
green-pass-network-c/
├── wrapper.h           # Socket wrapper function declarations
├── wrapper.c           # Error-checked wrappers for socket(), connect(), bind(), listen(), accept()
├── centroVaccinale.c   # Vaccination center server
├── serverV.c           # Green Pass storage server (with semaphore sync)
├── serverG.c           # Gateway server
├── clientA.c           # Vaccinated user client
├── clientS.c           # Green Pass checker client
└── clientT.c           # Green Pass authority client
```

---

## Author

**Raffaele Calcagno**  
B.Sc. Computer Science — Università degli Studi di Napoli "Parthenope"  
[rcal97.github.io](https://rcal97.github.io) · [github.com/Rcal97](https://github.com/Rcal97)
