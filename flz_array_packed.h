// flz_array_packed.h v0.1.0 - https://github.com/thedevbirb/flz_array_packed.h
//
// A generic packed bit-array for C. Stores an array of N-bit unsigned integers
// compactly within a backing store of 64-bit words.
// The element width (in bits) is set at compile time via the FLZ_BITS macro.
// MIT License

//
// Copyright (c) 2026 Lorenzo Feroleto
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.


#ifndef FLZ_ARRAY_PACKED_H
#define FLZ_ARRAY_PACKED_H

#include <stddef.h>
#include <stdint.h>

#define FLZ__stringify_inner(a) #a
#define FLZ__stringify(a) FLZ__stringify_inner(a)

#define FLZ__glue_inner(a, b) a##b
#define FLZ__glue(a, b) FLZ__glue_inner(a, b)

#if !defined(FLZ__assert_static)
#define FLZ__assert_static(condition, id) typedef int FLZ__glue(id, __LINE__)[(condition) ? 1 : -1]
#endif

#define FLZ__Word            uint64_t
#define FLZ__Word__bits      64
#define FLZ__Word__bits_log2 6

#if !defined(FLZ__trap)
#	if defined(__clang__) || defined(__GNUC__)
#		define FLZ__trap() __builtin_trap()
#	elif defined(_MSC_VER)
#		define FLZ__trap() __debugbreak()
#	else
#		error "FLZ__trap not defined for this compiler, provide one by defining FLZ__trap"
#	endif
#endif

#if !defined(FLZ__assert)
#define FLZ__assert(condition) do { if (!(condition)) { FLZ__trap(); } } while (0)
#endif

#if !defined(FLZ_DEFINITION)
#define FLZ_DEFINITION static inline
#endif

#endif // FLZ_ARRAY_PACKED_H

#if !defined(FLZ_BITS)
#error "FLZ_BITS must be defined before including flz_packed_array.h"
#endif

FLZ__assert_static(FLZ_BITS > 0,               FLZ_BITS_positive);
FLZ__assert_static(FLZ_BITS < FLZ__Word__bits, FLZ_BITS_size);

#define FLZ_BITS__max ((FLZ__Word)((FLZ__Word)1 << FLZ_BITS) - 1)

// Example: P17_Array
#define Array_Packed FLZ__glue(FLZ__glue(P, FLZ_BITS), _Array)
// Example: P17_Array__get
#define Array_Packed_method(method) FLZ__glue(Array_Packed, FLZ__glue(__, method))

typedef struct Array_Packed Array_Packed;
struct Array_Packed
{
	uint64_t *words;
	uint64_t  count;
};

FLZ_DEFINITION uint64_t
Array_Packed_method(index_max)(Array_Packed const par);

FLZ_DEFINITION FLZ__Word *
Array_Packed_method(word)(Array_Packed const par, uint64_t index);

FLZ_DEFINITION uint8_t
Array_Packed_method(bit_offset)(Array_Packed const par, uint64_t index);

FLZ_DEFINITION uint64_t
Array_Packed_method(get)(Array_Packed const par, uint64_t index);

FLZ_DEFINITION void
Array_Packed_method(set)(Array_Packed par, uint64_t index, uint64_t value);

#undef Array_Packed
#undef Array_Packed_method

#if defined(FLZ_IMPLEMENTATION)

#define Array_Packed FLZ__glue(FLZ__glue(P, FLZ_BITS), _Array)
#define Array_Packed_method(method) FLZ__glue(Array_Packed, FLZ__glue(__, method))

FLZ_DEFINITION uint64_t
Array_Packed_method(index_max)(Array_Packed const par)
{
	uint64_t total_bits = par.count * FLZ__Word__bits;
	uint64_t entry_count = total_bits / FLZ_BITS;
	uint64_t result = entry_count > 0 ? entry_count - 1 : 0;
	return result;
}

FLZ_DEFINITION FLZ__Word *
Array_Packed_method(word)(Array_Packed const par, uint64_t index)
{
	uint64_t maximum_index = Array_Packed_method(index_max)(par);

	FLZ__assert(index <= maximum_index);

	FLZ__Word bit_start  = (FLZ__Word)index * FLZ_BITS;
	uint64_t  word_index = bit_start / FLZ__Word__bits;

	FLZ__assert(word_index < par.count);
	FLZ__Word *word = &par.words[word_index];

	return word;
}

FLZ_DEFINITION uint8_t
Array_Packed_method(bit_offset)(Array_Packed const par, uint64_t index)
{
	(void)par;

	FLZ__Word bit_start = (FLZ__Word)index * FLZ_BITS;
	uint8_t   result    = (uint8_t)(bit_start % FLZ__Word__bits);

	return result;
}

FLZ_DEFINITION uint64_t
Array_Packed_method(get)(Array_Packed const par, uint64_t index)
{
	FLZ__Word const *word          = Array_Packed_method(word)(par, index);
	uint8_t          offset        = Array_Packed_method(bit_offset)(par, index);
	uint8_t          bits_in_first_word = FLZ__Word__bits - offset;

	FLZ__Word value;

	if (bits_in_first_word >= FLZ_BITS)
	{
		value = (*word >> offset) & FLZ_BITS__max;
	}
	else
	{
		uint8_t   bits_in_second_word  = FLZ_BITS - bits_in_first_word;
		FLZ__Word mask_for_second_word = ((FLZ__Word)1 << bits_in_second_word) - 1;

		FLZ__Word bits_from_first_word  = *word >> offset;
		FLZ__Word bits_from_second_word = (*(word + 1) & mask_for_second_word) << bits_in_first_word;

		value = bits_from_first_word | bits_from_second_word;
	}

	uint64_t result = (uint64_t)value;

	return result;
}

FLZ_DEFINITION void
Array_Packed_method(set)(Array_Packed par, uint64_t index, uint64_t value)
{
	FLZ__Word *word          = Array_Packed_method(word)(par, index);
	uint8_t    offset        = Array_Packed_method(bit_offset)(par, index);
	uint8_t    bits_in_first_word = FLZ__Word__bits - offset;

	FLZ__Word masked = (FLZ__Word)value & FLZ_BITS__max;

	if (bits_in_first_word >= FLZ_BITS)
	{
		FLZ__Word word_mask_for_entry = FLZ_BITS__max << offset;

		*word &= ~word_mask_for_entry;
		*word |= masked << offset;
	}
	else
	{
		uint8_t   bits_in_second_word  = FLZ_BITS - bits_in_first_word;
		FLZ__Word mask_for_first_word  = ((FLZ__Word)1 << bits_in_first_word) - 1;
		FLZ__Word mask_for_second_word = ((FLZ__Word)1 << bits_in_second_word) - 1;

		FLZ__Word first_word_cleared  = *word & ~(mask_for_first_word << offset);
		FLZ__Word first_word_written  = first_word_cleared | ((masked & mask_for_first_word) << offset);

		*word = first_word_written;

		FLZ__Word second_word_cleared = *(word + 1) & ~mask_for_second_word;
		FLZ__Word second_word_written = second_word_cleared | (masked >> bits_in_first_word);

		*(word + 1) = second_word_written;
	}
	return;
}

#undef Array_Packed
#undef Array_Packed_method

#endif // FLZ_IMPLEMENTATION
