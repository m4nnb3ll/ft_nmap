#include <string.h>
#include <stdlib.h>
#include "bitset.h"

/**
 * Creates a new bitset with the specified size.
 *
 * @param size The number of bits in the bitset.
 *
 * @return A pointer to the newly created bitset, or NULL if allocation fails.
 */
t_bitset *
bitset_create( size_t size )
{
	t_bitset * bitset = calloc( 1, sizeof( t_bitset ) );

	if ( ! bitset )
	{
		return NULL;
	}

	if ( ! bitset_init( bitset, size ) )
	{
		free( bitset );

		return NULL;
	}

	return bitset;
}

/**
 * Destroys a bitset and frees its memory.
 *
 * @param bitset The bitset to destroy.
 *
 * @return The destroyed bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_destroy( t_bitset * bitset )
{
	if ( ! bitset )
	{
		return NULL;
	}

	bitset_cleanup( bitset );

	free( bitset );

	return NULL;
}

/**
 * Initializes a bitset.
 *
 * @param bitset The bitset to initialize.
 * @param size The number of bits in the bitset.
 *
 * @return The initialized bitset, or NULL if the input was NULL or the initialization failed.
 */
t_bitset *
bitset_init( t_bitset * bitset, size_t size )
{
	if ( ! bitset )
	{
		return NULL;
	}

	if ( size <= 0 )
	{
		return NULL;
	}

	bitset->bits = calloc( ( size + 7 ) / 8, sizeof( uint8_t ) );

	if ( ! bitset->bits )
	{
		return NULL;
	}

	bitset->size = size;

	return bitset;
}

/**
 * Resizes a bitset to a new size.
 * 
 * @param bitset The bitset to resize.
 * @param new_size The new size of the bitset.
 * 
 * @return The resized bitset, or NULL if the input was NULL or the resizing failed.
 */
t_bitset *
bitset_resize( t_bitset * bitset, size_t new_size )
{
	if ( ! bitset )
	{
		return NULL;
	}

	if ( new_size <= 0 )
	{
		return NULL;
	}

	bitset->bits = realloc( bitset->bits, ( new_size + 7 ) / 8 );

	if ( ! bitset->bits )
	{
		return NULL;
	}

	bitset->size = new_size;

	return bitset;
}

/**
 * Cleans up a bitset.
 *
 * @param bitset The bitset to cleanup.
 *
 * @return The cleaned-up bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_cleanup(	t_bitset * bitset )
{
	if ( ! bitset )
	{
		return NULL;
	}

	free( bitset->bits );

	bitset->bits = NULL;
	bitset->size = 0;

	return bitset;
}

/**
 *
 * Sets a bit in the bitset.
 *
 * @param bitset The bitset to modify.
 * @param index The index of the bit to set.
 *
 * @return The modified bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_set( t_bitset * bitset, size_t index )
{
	if ( ! bitset )
	{
		return NULL;
	}

	if ( index >= bitset->size )
	{
		return NULL;
	}

	bitset->bits[ index / 8 ] |= 1 << ( index % 8 );

	return bitset;
}

/**
 *
 * Unsets a bit in the bitset.
 *
 * @param bitset The bitset to modify.
 * @param index The index of the bit to unset.
 *
 * @return The modified bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_unset( t_bitset * bitset, size_t index )
{
	if ( ! bitset )
	{
		return NULL;
	}

	if ( index >= bitset->size )
	{
		return NULL;
	}

	bitset->bits[ index / 8 ] &= ~( 1 << ( index % 8 ) );

	return bitset;
}

/**
 * Toggles a bit in the bitset.
 *
 * @param bitset The bitset to modify.
 * @param index The index of the bit to toggle.
 *
 * @return The modified bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_toggle( t_bitset * bitset, size_t index )
{
	if ( ! bitset )
	{
		return NULL;
	}

	if ( index >= bitset->size )
	{
		return NULL;
	}

	bitset->bits[ index / 8 ] ^= 1 << ( index % 8 );

	return bitset;
}

/**
 * Clears all bits in the bitset.
 *
 * @param bitset The bitset to clear.
 *
 * @return The cleared bitset, or NULL if the input was NULL.
 */
t_bitset *
bitset_clear( t_bitset * bitset )
{
	if ( ! bitset )
	{
		return NULL;
	}

	memset( bitset->bits, 0, ( bitset->size + 7 ) / 8 );

	return bitset;
}

/**
 * Tests a bit in the bitset.
 *
 * @param bitset The bitset to test.
 * @param index The index of the bit to test.
 *
 * @return true if the bit is set, false otherwise.
 */
bool
bitset_test( t_bitset const * bitset, size_t index )
{
	if ( ! bitset )
	{
		return false;
	}

	if ( index >= bitset->size )
	{
		return false;
	}

	return ( bitset->bits[ index / 8 ] & ( 1 << ( index % 8 ) ) ) != 0;
}

/**
 * Finds the index of the first occurrence of a specified bit value in the bitset, starting from a given index.
 *
 */
size_t
bitset_get_index( t_bitset const * bitset, bool value, size_t start_index )
{
	if ( ! bitset )
	{
		return ( size_t ) -1;
	}

	if ( start_index >= bitset->size )
	{
		return ( size_t ) -1;
	}

	for ( size_t i = start_index; i < bitset->size; i++ )
	{
		if ( bitset_test( bitset, i ) == value )
		{
			return i;
		}
	}

	return ( size_t ) -1;
}

/**
 * Finds the index of the last occurrence of a specified bit value in the bitset, starting from a given index and searching backwards.
 *
 * @param bitset The bitset to search.
 * @param value The bit value to search for (true for set bits, false for unset bits).
 * @param start_index The index (from the end) to start searching from (inclusive).
 *
 * @return The index of the last occurrence of the specified bit value, or (size_t)-1 if not found or if the input is invalid.
 */
size_t
bitset_get_last_index( t_bitset const * bitset, bool value, size_t start_index )
{
	if ( ! bitset )
	{
		return ( size_t ) -1;
	}

	if ( start_index >= bitset->size )
	{
		return ( size_t ) -1;
	}

	for ( size_t i = bitset->size - start_index; i > 0; i-- )
	{
		if ( bitset_test( bitset, i - 1 ) == value )
		{
			return i - 1;
		}
	}

	return ( size_t ) -1;
}
