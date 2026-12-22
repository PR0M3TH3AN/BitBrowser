// SPDX-License-Identifier: MIT
#pragma once
#include <pthread.h>
#include <sys/time.h>
#include <cmath>
#include <cstring>
#include <time.h>
int seen_lock(pthread_mutex_t*);
int seen_unlock(pthread_mutex_t*);
int seen_wake(pthread_cond_t*);
int seen_timedwait(pthread_cond_t*, pthread_mutex_t*, const struct timespec*);
#define pthread_mutex_lock seen_lock
#define pthread_mutex_unlock seen_unlock
// One and all are the same with one waiter, which is all there is with the switch off.
#define pthread_cond_signal seen_wake
#define pthread_cond_broadcast seen_wake
#define pthread_cond_timedwait seen_timedwait
