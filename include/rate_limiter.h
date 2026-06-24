#ifndef RATE_LIMITER_H
#define RATE_LIMITER_H

#include <pthread.h>
#include <semaphore.h>

typedef struct {
    int is_running;
    int max_tokens;
    int current_tokens;
    pthread_mutex_t mutex;
    sem_t sem_tokens;
    pthread_t refill_thread;
}RateLimiter;

void rate_limiter_init(RateLimiter* rl, int max_tokens);
void rate_limiter_wait(RateLimiter* rl);
void rate_limiter_destroy(RateLimiter* rl);

#endif