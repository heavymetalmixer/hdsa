#include "pool_alloc.h"

/**
 * @brief It adds a used a node to the free list.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] new_node Node to add to the free list, if it's null or the
 * same as self-head this function does nothing.
 */
static void hdsa_allocator_pool_free_list_add(hdsa_Allocator_Pool* const self, hdsa_Allocator_Pool_Free* const * const new_node)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((new_node), "new_node is null.\n");
    HDSA_BASIC_ASSERT((*new_node), "*new_node is null.\n");

    if (!(*new_node))
    {
        return;
    }

    if (self->head == *new_node)
    {
        puts("The tail and new_node are the same, no new node will be inserted in the free list.\n");
        return;
    }

    if (!self->head)
    {
        self->head = (*new_node);
        self->head->next = (hdsa_Allocator_Pool_Free*)0;
        return;
    }

    (*new_node)->next = self->head->next;
    self->head->next = (*new_node);
}

/**
 * @brief It removes a node from the free list so it can be used for an
 * allocation.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] previous_node Node previous to delete_node.
 * @param[in] delete_node Node to remove from the free list, must not be null.
 */
static void hdsa_allocator_pool_free_list_remove(hdsa_Allocator_Pool* const self, hdsa_Allocator_Pool_Free** const previous_node, hdsa_Allocator_Pool_Free* const * const delete_node)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((self->head), "The Allocator_Pool's head is null.\n");
    HDSA_BASIC_ASSERT((previous_node), "previous_node is null.\n");
    HDSA_BASIC_ASSERT((*previous_node), "The pointer previous_node is pointing to is null.\n");
    HDSA_BASIC_ASSERT((delete_node), "delete_node is null.\n");
    HDSA_BASIC_ASSERT((*delete_node), "The pointer delete_node is pointing to is null.\n");

    if (!(*delete_node))
    {
        return;
    }

    hdsa_Allocator_Pool_Free* next_node = (*delete_node)->next;

    if (self->head == (*delete_node))
    {
        self->head->next = (hdsa_Allocator_Pool_Free*)0;
        self->head = next_node;

        return;
    }

    if ((*previous_node) == self->head)
    {
        self->head->next = next_node;
        (*delete_node)->next = (hdsa_Allocator_Pool_Free*)0;

        return;
    }

    HDSA_BASIC_ASSERT(((ptrdiff_t)(*previous_node)->next == (ptrdiff_t)(*delete_node)), "*delete_node isn't the next of *previous_node");

    if ((*previous_node))
    {
        (*previous_node)->next = next_node;
    }

    (*delete_node)->next = (hdsa_Allocator_Pool_Free*)0;

    return;
}

/**
 * @brief It adds a used a node to the used list to be delivered to the user.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] new_node Node to add to the free list, must not be null not the
 * same as self->used_head.
 */
static void hdsa_allocator_pool_used_list_add(hdsa_Allocator_Pool* const self, hdsa_Allocator_Pool_Used* const * const new_node)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((new_node), "new_node is null.\n");
    HDSA_BASIC_ASSERT((*new_node), "*new_node is null.\n");
    HDSA_BASIC_ASSERT(((ptrdiff_t)(*new_node) != (ptrdiff_t)self->used_head), "*new_node is self->used_head.\n");

    if (!new_node)
    {
        return;
    }

    if (self->used_head == *new_node)
    {
        puts("The tail and new_node are the same, no new node will be inserted in the used list.\n");
        return;
    }

    if (!self->used_head)
    {
        self->used_head = *new_node;
        (*new_node)->next = (hdsa_Allocator_Pool_Used*)0;
        return;
    }

    (*new_node)->next = self->used_head->next;
    self->used_head->next = *new_node;
}

/**
 * @brief It removes a node from the used list so it can be turned into a free
 * list node.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] previous_node Previous used node to delete_node in the list, must
 * not be null.
 * @param[in] delete_node Node to remove from the free list, must not be null.
 */
static void hdsa_allocator_pool_used_list_remove(hdsa_Allocator_Pool* const self, hdsa_Allocator_Pool_Used** const previous_node, hdsa_Allocator_Pool_Used** const delete_node)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((self->used_head), "The Allocator_Pool's used_head is null.\n");
    HDSA_BASIC_ASSERT((delete_node), "delete_node is null.\n");
    HDSA_BASIC_ASSERT((*delete_node), "The pointer delete_node is pointing to is null.\n");

    if (!(*delete_node))
    {
        return;
    }

    hdsa_Allocator_Pool_Used* next_node = (*delete_node)->next;

    if (self->used_head == (*delete_node))
    {
        self->used_head->next = (hdsa_Allocator_Pool_Used*)0;
        self->used_head = next_node;

        return;
    }

    if ((*previous_node) == self->used_head)
    {
        self->used_head->next = next_node;
        (*delete_node)->next = (hdsa_Allocator_Pool_Used*)0;

        return;
    }

    if (!(*previous_node))
    {
        self->used_head = next_node;
        (*delete_node)->next = (hdsa_Allocator_Pool_Used*)0;
        return;
    }

    HDSA_BASIC_ASSERT(((ptrdiff_t)(*previous_node)->next == (ptrdiff_t)(*delete_node)), "*delete_node isn't the next of *previous_node");

    if ((*previous_node))
    {
        (*previous_node)->next = next_node;
    }

    (*previous_node)->next = next_node;
    (*delete_node)->next = (hdsa_Allocator_Pool_Used*)0;

    return;
}

/**
 * @brief Create 1 or more new free list nodes from memory space not being
 * used by any of the 2 lists.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] error_out The error struct pointer, must not be null.
 * @returns True if there's enough space to create a new free node, false
 * otherwise.
 */
static bool hdsa_allocator_pool_create_free_nodes(hdsa_Allocator_Pool* const self, hdsa_Error* const error_out)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((error_out), "The hdsa_Error pointer is null.\n");
    HDSA_BASIC_ASSERT((self->object_size >= (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free)), "object_size to initialize the Allocator_Pool is less than the alignment of hdsa_Allocator_Pool_Free.\n");
    HDSA_BASIC_ASSERT((self->object_alignment >= (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free)), "object_alignment is less than the alignment of hdsa_Allocator_Pool_Free.\n");

    hdsa_Allocator_Pool_Free* previous_node = (hdsa_Allocator_Pool_Free*)0;
    hdsa_Allocator_Pool_Free* new_node = (hdsa_Allocator_Pool_Free*)0;
    ptrdiff_t remaining_buffer_space = 0;
    ptrdiff_t node_size = (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Free) + self->object_size;

    self->used_total = ((self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC) && !self->used_head) ? self->v_alloc.last_block->used_block : self->used_total;

    remaining_buffer_space = self->v_alloc.committed_total - self->used_total;
    remaining_buffer_space = hdsa_common_round_to_multiple(remaining_buffer_space, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));
    remaining_buffer_space = (remaining_buffer_space > (self->v_alloc.committed_total - self->used_total)) ? remaining_buffer_space - (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free) : remaining_buffer_space;

    if (remaining_buffer_space < node_size)
    {
        error_out->code = HDSA_ERROR_ALLOCATION_NOT_ENOUGH_MEMORY;
        HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, remaining_buffer_space < node_size, __LINE__ - 3, "There's not enough extra space in the last_block/buffer to create a new free node.");

        return false;
    }

    // Making sure the first node is aligned to self->object_alignment
    new_node = (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC) ? (hdsa_Allocator_Pool_Free*)(hdsa_common_align_forward((ptrdiff_t)self->v_alloc.last_block + self->used_total, self->object_alignment)) : (hdsa_Allocator_Pool_Free*)(hdsa_common_align_forward((ptrdiff_t)self->v_alloc.buffer + self->used_total, self->object_alignment));

    hdsa_allocator_pool_free_list_add(self, &new_node);

    for (ptrdiff_t node_index = (self->used_total + node_size); node_index < remaining_buffer_space; node_index += node_size)
    {
        previous_node = new_node;
        new_node = (hdsa_Allocator_Pool_Free*)((ptrdiff_t)new_node + node_size);
        new_node->next = (hdsa_Allocator_Pool_Free*)0;
        previous_node->next = new_node;
    }

    /**
     * Once the loop ends new_node points to the last node both in the list and in
     * memory, so it's used to calculate how much allocated_ofset should grow to
     * represent all the memory being used by nodes.
     */
    self->used_total += (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC) ? (((ptrdiff_t)new_node + node_size) - ((ptrdiff_t)self->v_alloc.last_block + self->used_total)) : (((ptrdiff_t)new_node + node_size) - (ptrdiff_t)self->v_alloc.buffer + self->used_total);

    /**
     * Unlike hdsa_Allocator_List, in this Pool allocator the entire free node
     * is taken as allocated space.
     */
    if (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC)
    {
        self->v_alloc.last_block->used_block += self->used_total - self->v_alloc.last_block->used_block;
    }

    error_out->code = HDSA_ERROR_SUCCESS;

    return true;
}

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
)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((buffer_size > -1), "The buffer size to initialize the Allocator_Pool is less than 0.\n");
    HDSA_BASIC_ASSERT((object_size > -1), "The object size to initialize the Allocator_Pool is less than 0.\n");
    HDSA_BASIC_ASSERT((object_alignment > -1), "The object alignment to initialize the Allocator_Pool is less than 0.\n");

    hdsa_allocator_virtual_init_external(&self->v_alloc, buffer, buffer_size);
    self->allocation_amount = 0;
    self->used_total = 0;
    self->object_size = 0;
    self->object_alignment = 0;
    self->head = (hdsa_Allocator_Pool_Free*)0;
    self->used_head = (hdsa_Allocator_Pool_Used*)0;

    self->object_size = hdsa_common_round_to_multiple(object_size, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));
    self->object_alignment = hdsa_common_round_to_multiple(object_alignment, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));

    if (buffer && (buffer_size > 0))
    {
        if (!hdsa_allocator_pool_create_free_nodes(self, error_out))
        {
            return false;
        }
    }

    error_out->code = HDSA_ERROR_SUCCESS;

    return true;
}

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
)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((error_out), "The hdsa_Error pointer is null.\n");
    HDSA_BASIC_ASSERT((object_size > -1), "The object size to initialize the Allocator_Pool is less than 0.\n");
    HDSA_BASIC_ASSERT((object_alignment > -1), "The object alignment to initialize the Allocator_Pool is less than 0.\n");
    HDSA_BASIC_ASSERT((reserved_size > -1), "The reserved_size to initialize the Allocator_Pool is less than 1.\n");
    HDSA_BASIC_ASSERT((committed_size > -1), "The buffer size to initialize the Allocator_Pool is less than 1.\n");

    self->allocation_amount = 0;
    self->used_total = 0;
    self->object_size = 0;
    self->object_alignment = 0;
    self->head = (hdsa_Allocator_Pool_Free*)0;
    self->used_head = (hdsa_Allocator_Pool_Used*)0;

    self->object_size = hdsa_common_round_to_multiple(object_size, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));
    self->object_alignment = hdsa_common_round_to_multiple(object_alignment, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));
    ptrdiff_t node_size = (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Free) + object_size;

    if ((self->object_size > 0) && (self->object_alignment > 0))
    {
        reserved_size = hdsa_common_round_to_multiple(reserved_size, node_size);
        committed_size = hdsa_common_round_to_multiple(committed_size, node_size);
    }

    if (!hdsa_allocator_virtual_init_static(&self->v_alloc, reserved_size, committed_size, error_out))
    {
        return false;
    }

    if (reserved_size > 0)
    {
        self->allocation_amount += 1;

        if (!hdsa_allocator_pool_create_free_nodes(self, error_out))
        {
            return false;
        }
    }

    error_out->code = HDSA_ERROR_SUCCESS;

    return true;
}

/**
 * @brief Returns a pointer to the section of one of the used nodes to the
 * user. All free nodes were already created in the "init" functions.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[out] allocation_out Output pointer for the allocation, must not be
 * null.
 * @param[in] error_out Pointer to the error struct, must not be null.
 * @returns True if the allocation succeeds, false otherwise.
 */
bool hdsa_allocator_pool_allocate(hdsa_Allocator_Pool* const self, void** const allocation_out, hdsa_Error* const error_out)
{
    HDSA_BASIC_ASSERT((error_out), "The error struct must not be null.\n");
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
    HDSA_BASIC_ASSERT((allocation_out), "The allocation_out pointer is null.\n");

    puts("************************** LIST ALLOCATION ****************************\n");

    printf("allocation_amount before: %lld\n", self->allocation_amount);

    // hdsa_Allocator_Pool_Free and hdsa_Allocator_Pool_Used have the same size
    ptrdiff_t node_size = (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Free) + self->object_size;

    // If both heads are null, it means that there are no nodes in the buffer
    if (!self->head && !self->used_head)
    {
        if (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC)
        {
            if(!self->v_alloc.last_block)
            {
                error_out->code = HDSA_ERROR_ALLOCATION_NULL_BUFFER;
                HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, !self->v_alloc.last_block, __LINE__ - 3, "The Allocator_Pool's last_block is null, the pointer inside allocation_out will be set to null.\n");
                *allocation_out = (void*)0;

                return false;
            }

            if (!hdsa_allocator_pool_create_free_nodes(self, error_out))
            {
                *allocation_out = (void*)0;
                return false;
            }
        }
        else
        {
            if (!self->v_alloc.buffer)
            {
                error_out->code = HDSA_ERROR_ALLOCATION_NULL_BUFFER;
                HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, !self->v_alloc.buffer, __LINE__ - 3, "The Allocator_Pool's buffer is null, the pointer inside allocation_out will be set to null.\n");
                *allocation_out = (void*)0;

                return false;
            }

            if (!hdsa_allocator_pool_create_free_nodes(self, error_out))
            {
                *allocation_out = (void*)0;
                return false;
            }
        }
    }

    // Case: There are no free nodes available, all nodes are used nodes.
    if (!self->head && self->used_head)
    {
        if (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC)
        {
            if (!hdsa_allocator_virtual_commit(&self->v_alloc, node_size, allocation_out, error_out))
            {
                *allocation_out = (void*)0;
                return false;
            }

            if (!hdsa_allocator_pool_create_free_nodes(self, error_out))
            {
                *allocation_out = (void*)0;

                return false;
            }
        }
        else
        {
            error_out->code = HDSA_ERROR_ALLOCATION_NOT_ENOUGH_MEMORY;
            HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, !self->head && self->used_head, __LINE__ - 20, "There's not enough extra space in the buffer to allocate.");
            *allocation_out = (void*)0;

            return false;
        }
    }

    hdsa_Allocator_Pool_Free* current_head = self->head;
    hdsa_Allocator_Pool_Free* dummy_node = (hdsa_Allocator_Pool_Free*)0;

    // Remove self->head from the free list and turn it into a used node
    hdsa_allocator_pool_free_list_remove(self, &dummy_node, &current_head);
    hdsa_Allocator_Pool_Used* used_node = (hdsa_Allocator_Pool_Used*)((ptrdiff_t)current_head);
    used_node->next = (hdsa_Allocator_Pool_Used*)0;
    hdsa_allocator_pool_used_list_add(self, &used_node);

    // The usable address by the user starts right after the padding ends
    // void* result = (void*)((ptrdiff_t)node + padding);
    void* result = (void*)((ptrdiff_t)used_node + (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Used));
    self->allocation_amount += 1;

    printf("used_node: %p\n", (void*)used_node);
    printf("used_total: %lld\n", self->used_total);
    printf("allocation_amount after: %lld\n", self->allocation_amount);
    printf("self->head: %p\n", (void*)self->head);
    printf("self->used_head: %p\n", (void*)self->used_head);
    printf("Result: %p\n", result);

    *allocation_out = result;
    error_out->code = HDSA_ERROR_SUCCESS;

    return true;
}

/**
 * @brief Deallocates a used node if the user-provided pointer is a used node.
 * @param[in] self Allocator_Pool pointer, must not be null.
 * @param[in] ptr Pointer to the pointer being used byt the user. Both ptr and
 * *ptr must not be null. If the deallocation succeeds, then *ptr is set to
 * null.
 */
void hdsa_allocator_pool_deallocate(hdsa_Allocator_Pool* const self, const void* const ptr)
{
    HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");

    puts("------------------------------ LIST DEALLOCATION ----------------------------------\n");

    hdsa_Allocator_Pool_Used* ptr_node = (hdsa_Allocator_Pool_Used*)0;
    hdsa_Allocator_Pool_Used* used_node = (hdsa_Allocator_Pool_Used*)0;
    hdsa_Allocator_Pool_Used* previous_node = (hdsa_Allocator_Pool_Used*)0;
    hdsa_Allocator_Pool_Free* free_node = (hdsa_Allocator_Pool_Free*)0;

    if (!ptr)
    {
        puts("The pointer to deallocate from the Allocator_Pool is null.\n");
        return;
    }

    if (!self->used_head)
    {
        puts("The allocator has 0 allocated nodes.\n");
    }

    ptr_node = (hdsa_Allocator_Pool_Used*)((ptrdiff_t)ptr - (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Used));

    if (!ptr_node)
    {
        return;
    }

    // Find if ptr/used_node is really inside this allocator, and if so, where
    previous_node = (hdsa_Allocator_Pool_Used*)0;
    used_node = self->used_head;

    while (used_node && ((ptrdiff_t)used_node != (ptrdiff_t)ptr_node))
    {
        previous_node = used_node;
        used_node = used_node->next;
    }

    if ((ptrdiff_t)used_node != (ptrdiff_t)ptr_node)
    {
        return;
    }

    hdsa_allocator_pool_used_list_remove(self, &previous_node, &used_node);

    printf("allocation_amount before: %lld\n", self->allocation_amount);

    // Put the free_node in the same node ptr is
    free_node = (hdsa_Allocator_Pool_Free*)((ptrdiff_t)used_node);
    free_node->next = (hdsa_Allocator_Pool_Free*)0;
    hdsa_allocator_pool_free_list_add(self, &free_node);

    self->allocation_amount -= 1;

    printf("used_node: %p\n", (void*)used_node);
    printf("free_node: %p\n", (void*)free_node);
    printf("allocation_amount after: %lld\n", self->allocation_amount);
    printf("used_total: %lld\n", self->used_total);
}

// /**
//  * @brief In External mode it resets everything to 0 except
//  * self->v_alloc.committed total, the placement policy and the buffer/memory
//  * block. Then self->head is set to a node that covers the entire buffer (or
//  * the rest of the memory block after its header in Static Mode).
//  * @param[in] self Allocator_Pool pointer, must not be null.
//  */
// void hdsa_allocator_pool_reset(hdsa_Allocator_Pool* const self)
// {
//     HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");

//     printf(".............................. LIST RESET ..................................\n");

//     hdsa_allocator_virtual_reset(&self->v_alloc);

//     if (!self->v_alloc.last_block) // External mode always has a null last block
//     {
//         self->allocation_amount = 0;
//         self->used_total = 0;
//         self->allocated_offset = 0;
//         self->head = (hdsa_Allocator_Pool_Free*)0;
//         self->used_head = (hdsa_Allocator_Pool_Used*)0;

//         // Setting up the first node
//         self->head = (hdsa_Allocator_Pool_Free*)self->v_alloc.buffer;

//         if (self->v_alloc.buffer)
//         {
//             hdsa_Allocator_Pool_Free* dummy_node = (hdsa_Allocator_Pool_Free*)0;
//             hdsa_Error dummy_error;
//             hdsa_allocator_pool_create_free_node(self, &self->head, self->v_alloc.committed_total, &dummy_node, &dummy_error);
//         }

//         puts("The Allocator_Pool was empty or in External mode when trying to reset it. All the allocator data was set to 0 and a single free node was a assigned to self->head.\n");

//         return;
//     }

//     self->head = (hdsa_Allocator_Pool_Free*)0;
//     self->used_head = (hdsa_Allocator_Pool_Used*)0;
//     self->v_alloc.last_block->used_block = (ptrdiff_t)sizeof(hdsa_Allocator_Memory_Block);
//     self->used_total = self->v_alloc.last_block->used_block;

//     hdsa_Allocator_Pool_Free* dummy_node = (hdsa_Allocator_Pool_Free*)0;
//     hdsa_Error dummy_error;
//     hdsa_allocator_pool_create_free_node(self, &self->head, 1, &dummy_node, &dummy_error);
//     self->allocation_amount = 1;

//     puts("The Allocator_Pool has been reset!\n");
// }

// /**
//  * @brief It deallocates all the memory blocks and sets all the data in the
//  * allocator and "v_alloc" to 0/null.
//  *
//  * For External mode the pointer to the buffer is set to null.
//  * @param[in] self The Allocator_Stack pointer, must not be null.
//  */
// void hdsa_allocator_pool_give_back_memory(hdsa_Allocator_Pool* const self)
// {
//     HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");

//     hdsa_allocator_virtual_give_back_memory(&self->v_alloc);

//     self->allocated_offset = 0;
//     self->allocation_amount = 0;
//     self->head = (hdsa_Allocator_Pool_Free*)0;
//     self->used_head = (hdsa_Allocator_Pool_Used*)0;
//     self->used_total = 0;

//     puts("All the memory in the Allocator_Pool was given back to the OS or user.\n");
// }

// /**
//  * @brief Usually it does a new allocation, copies the data from the existing
//  * one and does a deallocation, but it's more complicated than that:
//  *
//  * 1) If "old_memory" is null or "old_size" is 0 the new allocation is done but
//  * there's no data copying.
//  *
//  * 2) On the other hand, if it ends up being the latest allocation then only
//  * resize the latest allocation, no data copying is done.
//  *
//  * Given that this function looks for the user-provided pointer to be a node
//  * inside the used list before doing anything else, it's quite slow if you
//  * wanna use it for anything that isn't reallocating the data inside
//  * old_memory in another node.
//  * @param[in] self The Allocator_Pool pointer, must not be null.
//  * @param[in] old_memory The existing allocation pointer. *old_memory can be
//  * null, if so, only the new allocation is done.
//  * @param[in] old_size Size of the existing allocation, must not be negative.
//  * It will be rounded up to a multiple of hdsa_Allocator_Pool_Free's
//  * alignment. If both sizes after the rounding end up being the same,
//  * this function does nothing and allocation_out will point to old_memory.
//  * @param[in] new_size New size for the allocation, must not be negative.
//  * If it's 0 old_memory is deallocated and both old_memory and the pointer
//  * allocation_out is pointing to are set to null. If it's at least 1 it will
//  * be rounded up to a multiple of hdsa_Allocator_Pool_Free's alignment.
//  * @param[in] new_alignment Alignment for the new allocation or resizing, must
//  * be at least 1, and it will be rounded up to hdsa_Allocator_Pool_Free's
//  * alignment.
//  * @param[out] allocation_out Output pointer to pointer for the allocation,
//  * must not be null.
//  *
//  * If the allocation fails, the pointer allocation_out is pointing to is set to
//  * null. If both sizes and aligments are the same (old_memory has its own
//  * alignment), or new_size is 0 then allocation_out will point to old_memory.
//  *
//  * Unlike resize in other allocators in this library, this version always does
//  * a copy of the data to a different node, regardless if *old_memory is the
//  * latest allocation or not.
//  * @param[out] error_out Pointer to the error struct, must not be null;
//  * @returns True if resizing succeeds in any of its variants, false otherwise.
//  */
// bool hdsa_allocator_pool_resize
// (
//     hdsa_Allocator_Pool* const self,
//     void** const old_memory,
//     ptrdiff_t new_size,
//     ptrdiff_t new_alignment,
//     void** const allocation_out,
//     hdsa_Error* const error_out
// )
// {
//     HDSA_BASIC_ASSERT((error_out), "The error struct must not be null.\n");
//     HDSA_BASIC_ASSERT((self), "The Allocator_Pool pointer is null.\n");
//     HDSA_BASIC_ASSERT((allocation_out), "The allocation_out pointer is null.\n");
//     HDSA_BASIC_ASSERT((old_memory), "The old_memory pointer is null.\n");
//     HDSA_BASIC_ASSERT((self->v_alloc.committed_total > 0), "The committed_total is 0 or negative.\n");
//     HDSA_BASIC_ASSERT((new_size > -1), "The size for the resized/new allocation can't be negative.\n");
//     HDSA_BASIC_ASSERT((new_alignment > 0), "The new alignment can't be negative nor 0.\n");

//     puts("*****************   LIST RESIZING!   ******************\n");

//     void* new_memory = (void*)0;
//     ptrdiff_t real_new_alignment = hdsa_common_round_to_multiple(new_alignment, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));
//     new_size = hdsa_common_round_to_multiple(new_size, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));

//     hdsa_Allocator_Pool_Used* old_node = (hdsa_Allocator_Pool_Used*)0;
//     hdsa_Allocator_Pool_Used* used_node = (hdsa_Allocator_Pool_Used*)0;

//     old_node = (hdsa_Allocator_Pool_Used*)((ptrdiff_t)*old_memory - (ptrdiff_t)sizeof(hdsa_Allocator_Pool_Used));
//     used_node = self->used_head;

//     // Find if ptr/used_node is really inside this allocator, and if so, where
//     while (used_node && ((ptrdiff_t)used_node != (ptrdiff_t)old_node))
//     {
//         used_node = used_node->next;
//     }

//     if ((ptrdiff_t)used_node != (ptrdiff_t)old_node)
//     {
//         error_out->code = HDSA_ERROR_ALLOCATION_EXISTING_NODE_NOT_FOUND;
//         HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, !self->v_alloc.buffer, __LINE__ - 3, "The Allocator_Pool couldn't find a used node that matches the pointer *old_memory.");

//         *allocation_out = (void*)0;
//         return false;
//     }

//     ptrdiff_t old_size = hdsa_common_round_to_multiple(old_node->section_size, (ptrdiff_t)_Alignof(hdsa_Allocator_Pool_Free));

//     // If both sizes are the same nothing is done
//     if (old_size == new_size)
//     {
//         error_out->code = HDSA_ERROR_SUCCESS;
//         *allocation_out = *old_memory;

//         return true;
//     }

//     /**
//      * The new size being 0 means only deallocation, and if succeeds
//      * *old_memory and *allocation_out are set to null.
//      */
//     if (new_size == 0)
//     {
//         hdsa_allocator_pool_deallocate(self, old_memory);
//         *allocation_out = *old_memory;
//         error_out->code = HDSA_ERROR_SUCCESS;

//         return true;
//     }

//     if (self->v_alloc.mode == HDSA_ALLOCATOR_VIRTUAL_STATIC)
//     {
//         if (!self->v_alloc.last_block)
//         {
//             ptrdiff_t maximum_size =  new_size + real_new_alignment - 1;

//             if (!hdsa_allocator_pool_init_static(self, maximum_size * 4, maximum_size, self->policy, error_out))
//             {
//                 *allocation_out = (void*)0;
//                 return false;
//             }
//         }
//     }
//     else
//     {
//         if (!self->v_alloc.buffer)
//         {
//             self->allocated_offset = 0;
//             self->allocation_amount = 0;
//             self->head = (hdsa_Allocator_Pool_Free*)0;
//             self->used_head = (hdsa_Allocator_Pool_Used*)0;
//             self->used_total = 0;

//             self->v_alloc.reserved_total = 0;
//             self->v_alloc.committed_total = 0;
//             self->v_alloc.last_block = (hdsa_Allocator_Memory_Block*)0;

//             error_out->code = HDSA_ERROR_ALLOCATION_NULL_BUFFER;
//             HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, !self->v_alloc.buffer, __LINE__ - 13, "While in External mode the Allocator_Pool has a null buffer when trying to resize an allocation.");

//             *allocation_out = (void*)0;
//             return false;
//         }
//     }

//     if (!hdsa_allocator_pool_allocate(self, new_size, real_new_alignment, (void**)&new_memory, error_out))
//     {
//         *allocation_out = new_memory;
//         return false;
//     }

//     // Choose the smallest of the 2 sizes and copy the data from old_memory to new_memory
//     ptrdiff_t copy_size = (old_size < new_size) ? old_size : new_size;
//     memcpy(new_memory, *old_memory, (size_t)copy_size);

//     *allocation_out = new_memory;
//     error_out->code = HDSA_ERROR_SUCCESS;

//     return true;
// }

// /**
//  * @brief Generic wrapper function for the Allocator_Interface. It has all the
//  * parameters any allocation function could need, but depending on the
//  * Allocation_Type value some of the parameters will be ignored.
//  */
// bool hdsa_allocator_pool_generic_function
// (
//     void* const allocator,
//     hdsa_Allocator_Behavior alloc_func,
//     void** old_allocation,
//     ptrdiff_t old_size,
//     ptrdiff_t new_size,
//     ptrdiff_t new_alignment,
//     void** const allocation_out,
//     hdsa_Error* const error_out
// )
// {
//     HDSA_BASIC_ASSERT((error_out), "The error struct must not be null.\n");
//     HDSA_BASIC_ASSERT((allocator), "The Allocator_Stack pointer is null.\n");
//     HDSA_BASIC_ASSERT((allocation_out), "The allocation_out pointer is null.\n");
//     HDSA_BASIC_ASSERT((old_size > -1), "The size for the existing allocation can't be negative.\n");
//     HDSA_BASIC_ASSERT((new_size > -1), "The size for the resized/new allocation can't be negative.\n");
//     HDSA_BASIC_ASSERT((new_alignment > 0), "The new alignment can't be negative nor 0.\n");

//     switch(alloc_func)
//     {
//         case HDSA_ALLOCATION_TYPE_ALLOCATION:
//         {
//             return hdsa_allocator_pool_allocate((hdsa_Allocator_Pool* const)allocator, new_size, new_alignment, allocation_out, error_out);
//         } break;

//         case HDSA_ALLOCATION_TYPE_DEALLOCATION:
//         {
//             hdsa_allocator_pool_deallocate((hdsa_Allocator_Pool* const)allocator, old_allocation);
//             error_out->code = HDSA_ERROR_SUCCESS;
//             return true;
//         } break;

//         case HDSA_ALLOCATION_TYPE_RESET:
//         {
//             hdsa_allocator_pool_reset((hdsa_Allocator_Pool* const)allocator);
//             error_out->code = HDSA_ERROR_SUCCESS;

//             return true;
//         } break;

//         case HDSA_ALLOCATION_TYPE_GIVE_BACK_MEMORY:
//         {
//             hdsa_allocator_pool_give_back_memory((hdsa_Allocator_Pool* const)allocator);
//             error_out->code = HDSA_ERROR_SUCCESS;

//             return true;
//         } break;

//         case HDSA_ALLOCATION_TYPE_RESIZE:
//         {
//             return hdsa_allocator_pool_resize((hdsa_Allocator_Pool* const)allocator, old_allocation, new_size, new_alignment, allocation_out, error_out);
//         } break;

//         default:
//         {
//             error_out->code = HDSA_ERROR_NOT_IMPLEMENTED;
//             HDSA_ERROR_FORMATED_STRING(error_out->description, error_out->code, Invalidad allocation type, __LINE__ - 1, "The provided allocation type doesn't exist or is yet to be implemented.");

//             return false;
//         } break;
//     }

//     return false;
// }

// /**
//  * @brief It creates a new Allocator_Interface struct from an Allocator_Pool
//  * pointer.
//  * @param[in] self Pointer to the Allocator_Pool, must not be null.
//  * @returns A copy to a new Allocator_Interface struct with self as the
//  * "allocator", and hdsa_allocator_pool_generic_function as the
//  * "generic_alloc_function".
//  */
// hdsa_Allocator_Interface hdsa_allocator_pool_create_interface(const hdsa_Allocator_Pool* const self)
// {
//     return (hdsa_Allocator_Interface){
//         (void*)self,
//         &hdsa_allocator_pool_generic_function
//     };
// }
