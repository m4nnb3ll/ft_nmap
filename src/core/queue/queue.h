#ifndef FT_QUEUE_H
#define FT_QUEUE_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

// Types
typedef bool ( * t_queue_predicate )( void const * );

// Structs
typedef struct
{
	void const ** elements;

	size_t capacity;
	size_t count;

	size_t head;
	size_t tail;

	// If true, the queue will not block on pop when empty, but will return NULL instead
	bool is_safe;
	// If true, the queue is closed and no more elements can be pushed
	bool is_closed;

	pthread_mutex_t locker;
	pthread_cond_t not_empty;
	pthread_cond_t not_full;
} t_queue;

// Functions
t_queue * queue_create( size_t capacity );
t_queue * queue_destroy( t_queue * queue );

t_queue * queue_init( t_queue * queue, size_t capacity );
t_queue * queue_cleanup( t_queue * queue );

t_queue * queue_push( t_queue * queue, void const * element );
void *    queue_pop( t_queue * queue );

bool      queue_any( t_queue * queue, t_queue_predicate predicate );

t_queue * queue_open( t_queue * queue );
t_queue * queue_close( t_queue * queue );

#endif
