#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#include "connection_pool.h"
#include "rate_limiter.h"

#define NUM_CLIENTS 12
#define RATE_LIMIT_MAX_TOKENS 5

typedef struct {
    int client_id;
    RateLimiter* rl;
    ConnectionPool* pool;
} ClientArgs;

void* client_task(void* arg){
    ClientArgs* args = (ClientArgs*)arg;
    int id = args->client_id;

    printf("[Klijent %d] Trazi pristup...\n",id);
    rate_limiter_wait(args->rl);

    printf("[Klijent %d] Prosao rate limiter i trazi konekciju...\n",id);
    int conn_id = connection_acquire(args->pool);

    printf("[Klijent %d] Izvrsava upit preko konekcije %d...\n",id, conn_id);
    usleep(800000);

    printf("[Klijent %d] Zavrsio i vraca konekciju %d...\n",id, conn_id);
    connection_release(args->pool,conn_id);

    return NULL;
}

int main(void)
{
    RateLimiter rl;
    ConnectionPool pool;

    rate_limiter_init(&rl,RATE_LIMIT_MAX_TOKENS);
    pool_init(&pool);
    printf("----------------------------------------------------------\n");
    printf("Sistem je pokrenut\nRate limiter : %d req/s\nPool size: %d\n",RATE_LIMIT_MAX_TOKENS,POOL_SIZE);
    printf("----------------------------------------------------------\n\n");

    pthread_t clients[NUM_CLIENTS];
    ClientArgs args[NUM_CLIENTS];

    for(int i = 0;i<NUM_CLIENTS;i++){
        args[i].client_id=i+1;
        args[i].pool = &pool;
        args[i].rl = &rl;

        pthread_create(&clients[i],NULL,client_task,&args[i]);
        usleep(50000);
    }

    for(int i = 0;i<NUM_CLIENTS;i++){
        pthread_join(clients[i],NULL);
    }

    printf("Svi klijenti su obradjeni, gasenje sistema...\n");
    pool_destroy(&pool);
    rate_limiter_destroy(&rl);

    return 0;
}


