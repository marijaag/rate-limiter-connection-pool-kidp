#ifndef CONNECTION_POOL_H
#define CONNECTION_POOL_H

#include <pthread.h>
#include <semaphore.h>

#define POOL_SIZE 3

typedef struct {
    int connections[POOL_SIZE];
    int available_connections_count;
    pthread_mutex_t mutex;
    sem_t sem_available;
} ConnectionPool;

void pool_init(ConnectionPool* pool);
int connection_acquire(ConnectionPool* pool);
void connection_release(ConnectionPool* pool, int conn_id);
void pool_destroy(ConnectionPool* pool);

#endif