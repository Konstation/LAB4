#ifndef SHARED_H
#define SHARED_H

#include <semaphore.h>

#define SHM_FILE "lab4_shm.dat"
#define BUF_SIZE 256

/* Состояния обмена: 0 — обычный результат, 1 — конец данных, 2 — деление на 0 */
typedef struct {
    sem_t empty; /* 1 — слот свободен, родитель может принять следующее */
    sem_t full;  /* 1 — слот занят, родитель может читать результат */
    int state;
    char buf[BUF_SIZE];
} shared_t;

#endif
