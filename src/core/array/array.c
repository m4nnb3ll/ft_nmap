#include <stdlib.h>
#include <string.h>
#include "../memory/memory.h"
#include "array.h"

/**
 * Creates a new dynamic array with the specified capacity and element size.
 *
 * @param capacity The initial capacity of the array.
 * @param element_size The size of each element in the array.
 *
 * @return A pointer to the newly created dynamic array, or NULL if memory allocation fails.
 */
t_array *
array_create( size_t capacity, size_t element_size )
{
	t_array * array = malloc( sizeof( t_array ) );

	if ( ! array )
	{
		return NULL;
	}

	if ( ! array_init( array, capacity, element_size ) )
	{
		free( array );

		return NULL;
	}

	return array;
}

/**
 * Destroys a dynamic array, freeing its memory and cleaning up its resources.
 *
 * @param array A pointer to the dynamic array to destroy.
 *
 * @return NULL after the array has been destroyed.
 */
t_array *
array_destroy( t_array * array )
{
	if ( ! array )
	{
		return NULL;
	}

	array_cleanup( array );

	free( array );

	return NULL;
}

/**
 * Initializes a dynamic array with the specified capacity and element size.
 *
 * @param array The array to initialize.
 * @param capacity The initial capacity of the array.
 * @param element_size The size of each element in the array.
 *
 * @return A pointer to the initialized dynamic array, or NULL if memory allocation fails.
 */
t_array *
array_init( t_array * array, size_t capacity, size_t element_size )
{
	if ( ! array )
	{
		return NULL;
	}

	array->elements = calloc( capacity, element_size );

	if ( ! array->elements )
	{
		return NULL;
	}

	if ( ! bitset_init( &array->bitset, capacity ) )
	{
		free( array->elements );

		return NULL;
	}

	array->capacity = capacity;
	array->element_size = element_size;
	array->count = 0;

	return array;
}

/**
 * Cleans up a dynamic array, freeing its elements and resetting its properties.
 *
 * @param array The array to clean up.
 *
 * @return A pointer to the cleaned-up dynamic array, or NULL if the input array is NULL.
 */
t_array *
array_cleanup( t_array * array )
{
	if ( ! array )
	{
		return NULL;
	}

	free( array->elements );

	bitset_cleanup( &array->bitset );

	array->capacity = 0;
	array->elements = NULL;
	array->element_size = 0;
	array->count = 0;

	return array;
}

/**
 * Pushes an element onto the dynamic array, resizing it if necessary.
 *
 * @param array The dynamic array to push the element onto.
 * @param element The element to push onto the array.
 *
 * @return A pointer to the dynamic array after the element has been pushed, or NULL if memory allocation fails.
 */
t_array *
array_push( t_array * array, void const * element )
{
	if ( ! array )
	{
		return NULL;
	}

	if ( array->count >= array->capacity )
	{
		size_t new_capacity = array->capacity * 2;

		void * new_elements = realloc( array->elements, new_capacity * array->element_size );

		if ( ! new_elements )
		{
			return NULL;
		}

		array->elements = new_elements;
		array->capacity = new_capacity;

		if ( ! bitset_resize( &array->bitset, new_capacity ) )
		{
			return NULL;
		}
	}

	array_set( array, bitset_get_index( &array->bitset, false, 0 ), element );

	return array;
}

/**
 * Pops an element from the dynamic array, reducing its count.
 *
 * @param array The dynamic array to pop the element from.
 * @param element A pointer to the element to store the popped value in.
 *
 * @return A pointer to the dynamic array after the element has been popped, or NULL if the array is empty or NULL.
 */
t_array *
array_pop( t_array * array, void * element )
{
	if ( ! array || array->count == 0 )
	{
		return NULL;
	}

	size_t last_index = bitset_get_last_index( &array->bitset, true, 0 );

	if ( element )
	{
		memcpy( element, ( t_byte * ) array->elements + last_index * array->element_size, array->element_size );
	}

	array->count -= 1;
	bitset_unset( &array->bitset, last_index );

	return array;
}

/**
 * Retrieves an element from the dynamic array at the specified index.
 *
 * @param array The dynamic array to retrieve the element from.
 * @param index The index of the element to retrieve.
 *
 * @return A pointer to the element at the specified index, or NULL if the index is out of bounds or the array is NULL.
 *
 */
void *
array_get( t_array const * array, size_t index )
{
	if ( ! array || ! bitset_test( &array->bitset, index ) )
	{
		return NULL;
	}

	return ( t_byte * ) array->elements + index * array->element_size;
}

/**
 * Sets an element in the dynamic array at the specified index.
 *
 * @param array The dynamic array to set the element in.
 * @param index The index of the element to set.
 * @param element The element to set at the specified index.
 *
 * @return A pointer to the dynamic array after the element has been set, or NULL if the index is out of bounds or the array is NULL.
 */
t_array *
array_set( t_array * array, size_t index, void const * element )
{
	if ( ! array || index >= array->capacity )
	{
		return NULL;
	}

	void * destination = ( t_byte * ) array->elements + index * array->element_size;

	if ( element )
	{
		memcpy( destination, element, array->element_size );
	}
	else
	{
		memset( destination, 0, array->element_size );
	}

	if ( ! bitset_test( &array->bitset, index ) )
	{
		array->count += 1;
		bitset_set( &array->bitset, index );
	}

	return array;
}

/**
 * Fills a dynamic array with the specified element, overwriting existing elements.
 *
 * @param array The dynamic array to fill.
 * @param element The element to fill the array with.
 *
 * @return A pointer to the dynamic array after it has been filled, or NULL if the array is NULL.
 */
t_array *
array_fill( t_array * array, void const * element )
{
	if ( ! array )
	{
		return NULL;
	}

	for ( size_t i = 0; i < array->capacity; i++ )
	{
		array_set( array, i, element );
	}

	return array;
}

/**
 * Checks if a dynamic array includes a specific element.
 *
 * @param array The dynamic array to check.
 * @param element The element to check for.\
 * @param compare A comparison function that returns 0 if the elements are equal,
 *   a negative value if the first element is less than the second, and a positive
 *   value if the first element is greater than the second.
 *
 * @return true if the element is found in the array, false otherwise.
 */
bool
array_includes( t_array const * array, void const * element, t_compare_fn compare )
{
	if ( ! array || ! compare )
	{
		return false;
	}

	for ( size_t i = 0, c = 0; c < array->count && i < array->capacity; i++ )
	{
		if ( ! bitset_test( &array->bitset, i ) )
		{
			continue;
		}

		void const * current = ( t_byte const * ) array->elements + i * array->element_size;

		if ( compare( current, element ) == 0 )
		{
			return true;
		}

		c += 1;
	}

	return false;
}

/**
 * Compares two unsigned shorts for sorting.
 *
 * @param a Pointer to the first unsigned short.
 * @param b Pointer to the second unsigned short.
 *
 * @return < 0 if `a < b`, > 0 if `a > b`, 0 if `a == b`.
 */
int
compare_ushort( void const * a, void const * b )
{
	unsigned short port_a = *( ( unsigned short const * ) a );
	unsigned short port_b = *( ( unsigned short const * ) b );

	if ( port_a < port_b )
	{
		return -1;
	}

	if ( port_a > port_b )
	{
		return 1;
	}

	return 0;
}

/**
 * Compares two integers for sorting.
 *
 * @param a Pointer to the first integer.
 * @param b Pointer to the second integer.
 *
 * @return < 0 if `a < b`, > 0 if `a > b`, 0 if `a == b`.
 */
int
compare_int( void const * a, void const * b )
{
	int int_a = *( ( int const * ) a );
	int int_b = *( ( int const * ) b );

	if ( int_a < int_b )
	{
		return -1;
	}

	if ( int_a > int_b )
	{
		return 1;
	}

	return 0;
}

/**
 * Compares two strings for sorting.
 *
 * @param a Pointer to the first string.
 * @param b Pointer to the second string.
 *
 * @return < 0 if `a < b`, > 0 if `a > b`, 0 if `a == b`.
 */
int
compare_string( void const * a, void const * b )
{
	char const * str_a = *( ( char const ** ) a );
	char const * str_b = *( ( char const ** ) b );

	return strcmp( str_a, str_b );
}
