#ifndef FT_ARRAY_H
#define FT_ARRAY_H

#include <stddef.h>
#include <stdbool.h>
#include "../bitset/bitset.h"

// Types
typedef int ( * t_compare_fn )( void const * a, void const * b );
typedef bool ( * t_predicate_fn )( void const * reference, void const * element );

// Macros
#define ARRAY_SIZE( array ) \
	( sizeof( array ) / sizeof( ( array )[ 0 ] ) )

// Structs
typedef struct
{
	void   * elements;
	size_t   element_size;

	size_t   capacity;
	size_t   count;

	// Bitset to track which elements are set
	t_bitset bitset;
} t_array;

// Functions
t_array * array_create( size_t capacity, size_t element_size );
t_array * array_destroy( t_array * array );

t_array * array_init( t_array * array, size_t capacity, size_t element_size );
t_array * array_cleanup( t_array * array );

t_array * array_push( t_array * array, void const * element );
t_array * array_pop( t_array * array, void * element );
void    * array_get( t_array const * array, size_t index );
t_array * array_set( t_array * array, size_t index, void const * element );

t_array * array_fill( t_array * array, void const * element );
bool      array_includes( t_array const * array, void const * element, t_compare_fn compare );

int compare_ushort( void const * a, void const * b );
int compare_int( void const * a, void const * b );
int compare_string( void const * a, void const * b );

#endif
