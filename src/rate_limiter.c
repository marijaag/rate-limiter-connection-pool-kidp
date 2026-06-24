#include "rate_limiter.h"
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

#define SLEEP_INTERVAL 1000000 //1s

static void* refill_worker(void* args){
    RateLimiter* rl = (RateLimiter*)args;

    while(rl->is_running){
        usleep(SLEEP_INTERVAL);

        pthread_mutex_lock(&rl->mutex);
        int needed = rl->max_tokens - rl->current_tokens;
        if(needed > 0){
            printf("\n[Rate Limiter]: Dodajem %d tokena...\n", needed);

            for(int i = 0 ;i<needed;i++){
                rl->current_tokens++;
                sem_post(&rl->sem_tokens);
            }
        }
        pthread_mutex_unlock(&rl->mutex);

    }

    return NULL;
}

void rate_limiter_init(RateLimiter* rl, int max_tokens){
    rl->max_tokens = rl->current_tokens = max_tokens;
    rl->is_running = 1;
    pthread_mutex_init(&rl->mutex, NULL);
    sem_init(&rl->sem_tokens,0,max_tokens);
    pthread_create(&rl->refill_thread,NULL, refill_worker, rl);
}

void rate_limiter_wait(RateLimiter* rl){
    sem_wait(&rl->sem_tokens);

    pthread_mutex_lock(&rl->mutex);
    rl->current_tokens--;
    pthread_mutex_unlock(&rl->mutex);

}

void rate_limiter_destroy(RateLimiter* rl){
    rl->is_running = 0;
    pthread_join(rl->refill_thread,NULL);
    pthread_mutex_destroy(&rl->mutex);
    sem_destroy(&rl->sem_tokens);
}