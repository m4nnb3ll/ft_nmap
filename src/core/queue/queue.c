#include <stdlib.h>
#include "queue.h"

/**
 * Create a new queue with the specified capacity
 *
 * @param capacity The capacity of the queue
 *
 * @return A pointer to the newly created queue, or NULL if memory allocation fails
 */
t_queue *
queue_create( size_t capacity )
{
	t_queue * queue = malloc( sizeof( t_queue ) );

	if ( ! queue )
	{
		return NULL;
	}

	if ( ! queue_init( queue, capacity ) )
	{
		free( queue );

		return NULL;
	}

	return queue;
}

/**
 * Destroy a queue and free its resources
 *
 * @param queue Pointer to the queue to destroy
 *
 * @return NULL after the queue has been destroyed
 */
t_queue *
queue_destroy( t_queue * queue )
{
	if ( ! queue )
	{
		return NULL;
	}

	queue_cleanup( queue );

	free( queue );

	return NULL;
}


/**
 * Queue initialization
 *
 * @param queue Pointer to the queue to initialize
 * @param capacity The size of the queue
 *
 * @return A pointer to the initialized queue, or NULL if initialization failed
 */
t_queue *
queue_init( t_queue * queue, size_t capacity )
{
	if ( ! queue || capacity == 0 )
	{
		return NULL;
	}

	queue->elements = malloc( capacity * sizeof( void * ) );

	if ( queue->elements == NULL )
	{
		return NULL;
	}

	queue->capacity = capacity;
	queue->count = 0;

	queue->head = 0;
	queue->tail = 0;

	queue->is_safe = false;
	queue->is_closed = false;

	pthread_mutex_init( &queue->locker, NULL );
	pthread_cond_init( &queue->not_empty, NULL );
	pthread_cond_init( &queue->not_full, NULL );

	return queue;
}

/**
 * Cleanup the queue and free associated resources
 *
 * @param queue Pointer to the queue to clean up
 *
 * @return A pointer to the cleaned-up queue, or NULL if the queue is NULL
 */
t_queue *
queue_cleanup( t_queue * queue )
{
	if ( ! queue )
	{
		return NULL;
	}

	free( queue->elements );

	pthread_cond_destroy( &queue->not_empty );
	pthread_cond_destroy( &queue->not_full );
	pthread_mutex_destroy( &queue->locker );

	queue->elements = NULL;

	queue->capacity = 0;
	queue->count = 0;

	queue->head = 0;
	queue->tail = 0;

	queue->is_safe = false;
	queue->is_closed = true;

	return queue;
}

/**
 * Push an element into the queue
 *
 * @param queue Pointer to the queue
 * @param element Pointer to the element to push
 *
 * @return A pointer to the queue, or NULL if the queue is closed
 */
t_queue *
queue_push( t_queue * queue, void const * element )
{
	if ( ! queue || ! element )
	{
		return NULL;
	}

	pthread_mutex_lock( &queue->locker );

	while ( ! queue->is_closed && queue->count == queue->capacity )
	{
		pthread_cond_wait( &queue->not_full, &queue->locker );
	}

	if ( queue->is_closed )
	{
		pthread_mutex_unlock( &queue->locker );

		return NULL;
	}

	queue->elements[ queue->tail ] = element;
	queue->count++;

	queue->tail = ( queue->tail + 1 ) % queue->capacity;

	pthread_cond_signal( &queue->not_empty );

	pthread_mutex_unlock( &queue->locker );

	return queue;
}

/**
 * Pop an element from the queue
 *
 * @param queue Pointer to the queue
 *
 * @return The popped element, or NULL if the queue is closed and empty
 */
void *
queue_pop( t_queue * queue )
{
	if ( ! queue )
	{
		return NULL;
	}

	pthread_mutex_lock( &queue->locker );

	while ( ! queue->is_safe && ! queue->is_closed && queue->count == 0 )
	{
		pthread_cond_wait( &queue->not_empty, &queue->locker );
	}

	if ( queue->count == 0 )
	{
		pthread_mutex_unlock( &queue->locker );

		return NULL;
	}

	void const * element = queue->elements[ queue->head ];

	queue->count--;
	queue->head = ( queue->head + 1 ) % queue->capacity;

	pthread_cond_signal( &queue->not_full );

	pthread_mutex_unlock( &queue->locker );

	return ( void * ) element;
}

/**
 * Check if any element in the queue satisfies the given predicate
 *
 * @param queue Pointer to the queue
 * @param predicate The predicate to check against each element
 *
 * @return true if any element satisfies the predicate, false otherwise
 */
bool
queue_any( t_queue * queue, t_queue_predicate predicate )
{
	if ( ! queue || ! predicate )
	{
		return false;
	}

	pthread_mutex_lock( &queue->locker );

	bool result = false;

	for ( size_t i = 0; i < queue->count; i++ )
	{
		size_t index = ( queue->head + i ) % queue->capacity;

		if ( predicate( queue->elements[ index ] ) )
		{
			result = true;
			break;
		}
	}

	pthread_mutex_unlock( &queue->locker );

	return result;
}

/**
 * Open the queue for pushing
 *
 * @param queue Pointer to the queue to open
 *
 * @return A pointer to the opened queue
 */
t_queue *
queue_open( t_queue * queue )
{
	if ( ! queue )
	{
		return NULL;
	}

	pthread_mutex_lock( &queue->locker );

	queue->is_closed = false;

	pthread_cond_broadcast( &queue->not_empty );
	pthread_cond_broadcast( &queue->not_full );

	pthread_mutex_unlock( &queue->locker );

	return queue;
}

/**
 * Close the queue for pushing
 *
 * @param queue Pointer to the queue to close
 *
 * @return A pointer to the closed queue
 */
t_queue *
queue_close( t_queue * queue )
{
	if ( ! queue )
	{
		return NULL;
	}

	pthread_mutex_lock( &queue->locker );

	queue->is_closed = true;

	pthread_cond_broadcast( &queue->not_empty );
	pthread_cond_broadcast( &queue->not_full );

	pthread_mutex_unlock( &queue->locker );

	return queue;
}
