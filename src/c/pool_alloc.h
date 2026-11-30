#ifndef HDSA_ALLOCATOR_POOL_H
#define HDSA_ALLOCATOR_POOL_H

#include <stdio.h>

#include "common.h"
#include "allocator_interface.h"
#include "virtual_alloc.h"

typedef struct hdsa_Allocator_Pool_Free hdsa_Allocator_Pool_Free;
typedef struct hdsa_Allocator_Pool_Used hdsa_Allocator_Pool_Used;

/**
 * @brief Object Pool exist for the sake for storing several objects of the
 * same type, so they can be resused instead of going through all the process
 * of allocating, initializing and destroying for each object, by reusing
 * objects inside of it that aren't being used. Pool allocators, or "memory
 * pools" are the ones that manage the memory under this pattern.
 *
 * Pool allocators are similar to "free list allocators" as they keep track
 * of which nodes are free with a linked list. In this particular pool
 * allocator, just like in hdsa_Allocator_List there are 2 linked lists:
 * Free and Used. This so the allocator can keep track of which nodes are used
 * to prevent the user from trying to deallocate a pointer that doesn't belong
 * to one of the "used nodes".
 *
 * The main thing about pool allocators is that they set every "section" to
 * have the same size and alignment, plus a header to check if it's a free or
 * used node.
 *
 * It has 2 modes that change the arena's behavior: External and Static.
 *
 * 1) External sets a user-provided buffer that doesn't grow.
 *
 * 2) Static uses the internal Allocator_Virtual to do a virtual memory
 * allocation and create a "Memory Block" with it. The maximum size this block
 * will have is called "reserved memory", and the current usable memory in the
 * block (that can grow as long as it doesn't go beyond reserved) is called
 * "committed memory". Allocations that need to go above the current committed
 * memory result in the Stack asking the OS for more committed memory, growing
 * the committed memory, no need to do a reallocation/resizing of the existing
 * data in the block. If an allocation that needs more committed memory goes
 * beyond the reserved memory an error is given back to the user.
 *
 * Just like the other allocators in this library can also reset to allocate
 * from the beginning without getting rid of all the available memory.
 *
 * "v_alloc" is the internal Allocator_Virtual that performs the virtual memory
 * allocations.
 *
 * "head" Head of the free list of nodes. The Allocator_Pool is initialized
 * with a single free node for head, and it's next and previous nodes are null.
 * If it's null it means the allocator has no nodes at all, or all the free
 * already turned into used nodes.
 *
 * "used_head" Head of the used list of nodes. The Allocator_Pool is
 * initialized with used_head being null. If it's null it means all nodes are
 * free nodes or the allocator has no nodes at all.
 *
 * "node_total" Sum of all the nodes in both lists.
 *
 * "allocation_amount" saves how many allocations the user has requested (plus
 * 1 in Static mode for the block's header), not the virtual committed nor
 * reserved memory. The "allocations" is also the amount of used nodes.
 *
 * "used_total" saves the sum of all the used memory the buffer/memory block,
 * the sum of everything inside used nodes, and the header and footer from free
 * nodes (and the size of the Memory Block for Static mode). In Static mode
 * v_alloc.last_block->used_block has the same number.
 *
 * "v_alloc.committed_total" is used as the v_alloc.buffer's (External mode) or
 * sum of all blocks' "length" or "capacity" (Static). Also, in External mode
 * "v_alloc.reserved_total" contains the same number.
 */
typedef struct hdsa_Allocator_Pool
{
    hdsa_Allocator_Virtual v_alloc; // v_alloc.committed_total is used as the buffer length
    hdsa_Allocator_Pool_Free* head;
    hdsa_Allocator_Pool_Used* used_head;
    ptrdiff_t object_size;
    ptrdiff_t object_alignment;
    ptrdiff_t allocation_amount;
    ptrdiff_t used_total;
} hdsa_Allocator_Pool;

/**
 * @brief Header for the "free nodes".
 * "previous" The previous node in the free list. Only "head" has previous as
 * null.
 *
 * "next" The next node in the free list. Only the last node in the free list
 * has next as null.
 */
typedef struct hdsa_Allocator_Pool_Free
{
    hdsa_Allocator_Pool_Free* next;
} hdsa_Allocator_Pool_Free;

/**
 * @brief Header for the "used nodes".
 *
 * "previous" The previous node in the used list. Only "head" has previous as
 * null.
 *
 * "next" The next node in the used list. Only the last node in the used list
 * has next as null.
 */
typedef struct hdsa_Allocator_Pool_Used
{
    hdsa_Allocator_Pool_Used* next;
} hdsa_Allocator_Pool_Used;

/**
 * @brief It initializes the Allocator_Pool with an existing buffer of a
 * certain size.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] buff Buffer being assigned to the Allocator_Pool. It can be
 * null but make sure to change it later on. If it is null or size is 0, all
 * the allocator's data is set to 0/null.
 * @param[in] buffer_size Size of the buffer in bytes, must be at least 0.
 * @param[in] object_size Size of the data that each node will have in its
 * section. It will be rounded up to a multiple of the alignment of
 * hdsa_Allocator_Pool_Free.
 * @param[in] object_alignment Alignment for the data that each node will have
 * in its section. It will be rounded up to a multiple of the alignment of
 * hdsa_Allocator_Pool_Free.
 * @param[in] error_out The error struct pointer, must not be null.
 * @returns True if the first node creation succeeds, false otherwise.
 */
bool hdsa_allocator_pool_init_external
(
    hdsa_Allocator_Pool* const self,
    void* buffer,
    ptrdiff_t buffer_size,
    ptrdiff_t object_size,
    ptrdiff_t object_alignment,
    hdsa_Error* const error_out
);

/**
 * @brief It initializes the Allocator_Pool with sizes for reserved and
 * committed memory for a first virtual memory allocation inside the function.
 *
 * The allocator will only hold one Memory Block at a time so to change the
 * reserved amount, the current block must be deallocated first and then to
 * perform a new allocation with the new reserved amount.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] reserved_size Maximum size of the block in bytes, must be at
 * least 0. It will be rounded to a multiple of hdsa_virtual_granularity_size.
 *
 * If it's 0 no allocation will be done.
 * @param[in] committed_size Size of the usable block in bytes, must be at
 * least 0. It will be rounded to a multiple of hdsa_virtual_page_size.
 * @param[in] object_size Size of the data that each node will have in its
 * section. It will be rounded up to a multiple of the alignment of
 * hdsa_Allocator_Pool_Free.
 * @param[in] object_alignment Alignment for the data that each node will have
 * in its section. It will be rounded up to a multiple of the alignment of
 * hdsa_Allocator_Pool_Free.
 * @param[in] error_out The error struct pointer, must not be null.
 * @returns True if the first allocation and first node creation succeed, false
 * otherwise.
 */
bool hdsa_allocator_pool_init_static
(
    hdsa_Allocator_Pool* const self,
    ptrdiff_t reserved_size,
    ptrdiff_t committed_size,
    ptrdiff_t object_size,
    ptrdiff_t object_alignment,
    hdsa_Error* const error_out
);

/**
 * @brief Returns a pointer to the section of one of the used nodes to the
 * user. All free nodes were already created in the "init" functions.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[out] allocation_out Output pointer for the allocation, must not be
 * null.
 * @param[in] error_out Pointer to the error struct, must not be null.
 * @returns True if the allocation succeeds, false otherwise.
 */
bool hdsa_allocator_pool_allocate(hdsa_Allocator_Pool* const self, void** const allocation_out, hdsa_Error* const error_out);

/**
 * @brief Deallocates a used node if the user-provided pointer is a used node.
 * @param[in] self Allocator_List pointer, must not be null.
 * @param[in] ptr Pointer being used byt the user, must not be null.
 */
void hdsa_allocator_pool_deallocate(hdsa_Allocator_Pool* const self, const void* const ptr);

/**
 * @brief In External mode it resets everything to 0 except
 * self->v_alloc.committed total and the buffer/memory block. Then self->head
 * is set to a node that covers the entire buffer (or the rest of the memory
 * block after its header in Static Mode).
 * @param[in] self Allocator_Pool pointer, must not be null.
 */
void hdsa_allocator_pool_reset(hdsa_Allocator_Pool* const self);

/**
 * @brief It deallocates all the memory blocks and sets all the data in the
 * allocator and "v_alloc" to 0/null.
 *
 * For External mode the pointer to the buffer is set to null.
 * @param[in] self The Allocator_Stack pointer, must not be null.
 */
void hdsa_allocator_pool_give_back_memory(hdsa_Allocator_Pool* const self);

/**
 * @brief Usually it does a new allocation, copies the data from the existing
 * one and does a deallocation, but it's more complicated than that:
 *
 * 1) If "old_memory" is null or "old_size" is 0 the new allocation is done but
 * there's no data copying.
 *
 * 2) On the other hand, if it ends up being the latest allocation then only
 * resize the latest allocation, no data copying is done.
 *
 * Given that this function looks for the user-provided pointer to be a node
 * inside the used list before doing anything else, it's quite slow if you
 * wanna use it for anything that isn't reallocating the data inside
 * old_memory in another node.
 * @param[in] self The Allocator_Pool pointer, must not be null.
 * @param[in] old_memory The existing allocation pointer. *old_memory can be
 * null, if so, only the new allocation is done.
 * @param[in] new_size Must not be negative. If it's 0 old_memory is
 * deallocated and both old_memory and the pointer allocation_out is pointing
 * to are set to null. If it's bigger than 0 then a reallocation happens.
 * @param[in] new_alignment Alignment for the new allocation or resizing, must
 * be at least 1, and it will be rounded up to hdsa_Allocator_Pool_Free's
 * alignment.
 * @param[out] allocation_out Output pointer to pointer for the allocation,
 * must not be null.
 *
 * If the allocation fails, the pointer allocation_out is pointing to is set to
 * null. If both sizes and aligments are the same (old_memory has its own
 * alignment), or new_size is 0 then allocation_out will point to old_memory.
 *
 * Unlike resize in other allocators in this library, this version always does
 * a copy of the data to a different node, regardless if *old_memory is the
 * latest allocation or not.
 * @param[out] error_out Pointer to the error struct, must not be null;
 * @returns True if resizing succeeds in any of its variants, false otherwise.
 */
bool hdsa_allocator_pool_reallocate
(
    hdsa_Allocator_Pool* const self,
    void** const old_memory,
    ptrdiff_t new_size,
    void** const allocation_out,
    hdsa_Error* const error_out
);

/**
 * @brief Generic wrapper function for the Allocator_Interface. It has all the
 * parameters any allocation function could need, but depending on the
 * Allocation_Type value some of the parameters will be ignored.
 */
bool hdsa_allocator_pool_generic_function
(
    void* const allocator,
    hdsa_Allocator_Behavior alloc_func,
    void** old_allocation,
    ptrdiff_t old_size,
    ptrdiff_t new_size,
    ptrdiff_t new_alignment,
    void** const allocation_out,
    hdsa_Error* const error_out
);

/**
 * @brief It creates a new Allocator_Interface struct from an Allocator_Pool
 * pointer.
 * @param[in] self Pointer to the Allocator_Pool, must not be null.
 * @returns A copy to a new Allocator_Interface struct with self as the
 * "allocator", and hdsa_allocator_pool_generic_function as the
 * "generic_alloc_function".
 */
hdsa_Allocator_Interface hdsa_allocator_pool_create_interface(const hdsa_Allocator_Pool* const self);


#endif // HDSA_ALLOCATOR_POOL_H
