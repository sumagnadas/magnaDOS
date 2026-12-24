#include "stdint.h"
#include "stdbool.h"
#include "kernel/misc/common.h"
#include "kernel/helpers.h"
#include "kernel/memory/alloc.h"
#include "kernel/memory/slab.h"
#include "drivers/video/tty.h"

struct slab_n
{
    slab_n *next;
} __attribute__((packed));
struct slab_h
{
    uint16_t obj_use;  // no of objects in use
    slab_n *free_list; // free list set up like a stack for finding free objects
} __attribute__((packed));
struct cache
{
    char *name;           // name of cache
    list_node *slab_use;  // linked list of slabs in use (uint32_t)
    list_node *slab_full; // linked list of full slabs or they will be lost  (uint32_t)
    list_node *slab_free; // linked list of free slabs (uint32_t)
    uint16_t size;        // size of objects in bytes
} __attribute__((packed));

cache *cache_init(char *obj_name, int size)
{
    cache *kcache = (cache *)kmap(sizeof(cache), false);
    kcache->name = (char *)kmap(strlen(obj_name) + 1, false);
    kcache->size = size;
    kcache->slab_free = kcache->slab_use = 0;
    return kcache;
}

void cache_grow(cache *c)
{
    // get memory for new slab
    uintptr_t addr = (uintptr_t)kmap(4096, true);
    slab_h *header = (slab_h *)(addr);

    // initialize the object
    header->obj_use = 0;
    for (int off = 1; 4096 - ((off * c->size) + sizeof(slab_h)) >= c->size; off++)
    {
        uintptr_t obj = (addr + sizeof(slab_h)) + (off - 1) * c->size; // first obj addr + offset * size
        slab_n *node = (slab_n *)obj;
        node->next = (slab_n *)(obj + c->size);
    }
    header->free_list = (slab_n *)((addr) + sizeof(slab_h)); // assign the first object to the free_list;

    // Add to slab_free list
    list_node *new_slab = (list_node *)kmap(sizeof(list_node), false);
    new_slab->val = addr;
    new_slab->next = c->slab_free;
    c->slab_free = new_slab;
}

// TODO: remove recursion and redundant code if necessary.
void *get_obj(cache *c)
{
    list_node *use_top = c->slab_use;
    uintptr_t obj;
    if (use_top) // take from slabs in use
    {
        // get object
        slab_h *slab = (slab_h *)use_top->val;
        obj = (uintptr_t)(slab->free_list);
        slab->free_list = slab->free_list->next;
        slab->obj_use += 1;

        // if all objects in use (free list reached end), put to full
        if (slab->free_list == 0)
        {
            list_node *nxt_use = use_top->next;
            use_top->next = c->slab_full;
            c->slab_full = use_top;
            c->slab_use = nxt_use;
        }
    }
    else // take from fully free slabs
    {
        list_node *free_top = c->slab_free;
        if (free_top)
        {
            // get object
            slab_h *slab = (slab_h *)free_top->val;
            obj = (uintptr_t)(slab->free_list);
            slab->free_list = slab->free_list->next;
            slab->obj_use += 1;

            // move to use list
            list_node *nxt_free = free_top->next;
            free_top->next = c->slab_use;
            c->slab_use = free_top;
            c->slab_free = nxt_free;
        }
        else
        {
            // grow cache as no free object available
            cache_grow(c);
            // return object by calling this function again
            obj = (uintptr_t)get_obj(c);
        }
    }
    return (void *)obj;
}

void free_obj(cache *c, void *obj)
{
    // Return the object to the slab.
    uintptr_t slab_addr = ALIGN((uintptr_t)obj);
    slab_h *slab = (slab_h *)slab_addr;
    slab_n *node = (slab_n *)obj;
    node->next = slab->free_list;
    slab->free_list = node;
    slab->obj_use--;

    // if initially in full list,
    if (slab->free_list->next == 0)
    {
        // ...transfer to use list.
        list_node *full = c->slab_full, *prev = 0;
        while (full && full->val != slab_addr)
        {
            prev = full;
            full = full->next;
        }
        if (full != 0)
        {
            if (full == c->slab_full)
            {
                c->slab_full = c->slab_full->next;
            }
            else
                prev->next = full->next;
            full->next = c->slab_use;
            c->slab_use = full;
        }
    }
    // if no objs in use,
    if (slab->obj_use == 0)
    {
        // ...transfer to free list.
        list_node *use = c->slab_use, *prev = 0;
        while (use && use->val != slab_addr)
        {
            prev = use;
            use = use->next;
        }
        if (use != c->slab_use)
            prev->next = use->next;
        else
            c->slab_use = c->slab_use->next;
        use->next = c->slab_free;
        c->slab_free = use;
    }
}
uint16_t slab_get_use(uintptr_t obj)
{
    uintptr_t slab = ALIGN((uintptr_t)obj);
    return ((slab_h *)slab)->obj_use;
}