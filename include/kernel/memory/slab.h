typedef struct slab_n slab_n;
typedef struct slab_h slab_h;
typedef struct cache cache;

cache *cache_init(char *obj_name, int size);
void *get_obj(cache *c);
void free_obj(cache *c, void *obj);
uint16_t slab_get_use(uintptr_t obj);