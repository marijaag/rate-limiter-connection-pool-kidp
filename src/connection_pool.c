#include "connection_pool.h"

void pool_init(ConnectionPool* pool){
    pool->available_connections_count = POOL_SIZE;
    for(int i = 0;i<POOL_SIZE;i++){
        pool->connections[i] = i+1;
    }
    pthread_mutex_init(&pool->mutex,NULL);
    sem_init(&pool->sem_available,0,POOL_SIZE);
}

int connection_acquire(ConnectionPool* pool){
    sem_wait(&pool->sem_available);

    pthread_mutex_lock(&pool->mutex);
    int conn_id = pool->connections[--pool->available_connections_count];
    pthread_mutex_unlock(&pool->mutex);

    return conn_id;
}

void connection_release(ConnectionPool* pool, int conn_id){
    pthread_mutex_lock(&pool->mutex);
    pool->connections[pool->available_connections_count++] = conn_id;
    pthread_mutex_unlock(&pool->mutex);

    sem_post(&pool->sem_available);
}

void pool_destroy(ConnectionPool* pool){
    pthread_mutex_destroy(&pool->mutex);
    sem_destroy(&pool->sem_available);
}

