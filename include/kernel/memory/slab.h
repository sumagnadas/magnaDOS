#ifndef _SLABH_
#define _SLABH_

typedef struct slab_n slab_n;
typedef struct slab_h slab_h;
typedef struct cache cache;

/* Initialize a cache with the specified size with a name*/
cache *cache_init(char *obj_name, int size);

/* Get object from a not-full slab */
void *get_obj(cache *c);

/* Frees object and adds it back to slab freelist */
void free_obj(cache *c, void *obj);

/* Get number of objects in use for the slab */
uint16_t slab_get_use(uintptr_t obj);
#endif