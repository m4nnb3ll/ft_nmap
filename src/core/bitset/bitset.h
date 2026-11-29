#ifndef FT_BITSET_H
#define FT_BITSET_H

#include <stdbool.h>
#include "../memory/memory.h"

// Structs
typedef struct
{
	t_byte * bits;
	size_t   size;
} t_bitset;

// Functions
t_bitset * bitset_create( size_t size );
t_bitset * bitset_destroy( t_bitset * bitset );

t_bitset * bitset_init( t_bitset * bitset, size_t size );
t_bitset * bitset_resize( t_bitset * bitset, size_t new_size );
t_bitset * bitset_cleanup( t_bitset * bitset );

t_bitset * bitset_set( t_bitset * bitset, size_t index );
t_bitset * bitset_unset( t_bitset * bitset, size_t index );
t_bitset * bitset_toggle( t_bitset * bitset, size_t index );
t_bitset * bitset_clear( t_bitset * bitset );

bool       bitset_test( t_bitset const * bitset, size_t index );

size_t     bitset_get_index( t_bitset const * bitset, bool value, size_t start_index );
size_t     bitset_get_last_index( t_bitset const * bitset, bool value, size_t start_index );

#endif
