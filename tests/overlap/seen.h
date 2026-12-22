// SPDX-License-Identifier: MIT
#pragma once
#include <pthread.h>
int seen_lock(pthread_mutex_t*);
int seen_unlock(pthread_mutex_t*);
int seen_signal(pthread_cond_t*);
int seen_wait(pthread_cond_t*, pthread_mutex_t*);
#define pthread_mutex_lock seen_lock
#define pthread_mutex_unlock seen_unlock
#define pthread_cond_signal seen_signal
#define pthread_cond_wait seen_wait
