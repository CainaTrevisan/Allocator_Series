#include <stdio.h>
#include "pool.h" 

int main(void) {

    typedef struct Dummy {
        char dummy[128];
    } Dummy;

    Pool pool = pool_init(sizeof(Dummy), 10);
    pool_print(pool);
    Dummy * i = pool_alloc(&pool);
    printf("%p\n", i);
    Dummy * j = pool_alloc(&pool);
    printf("%p\n", j);
    pool_print(pool);
    pool_free(&pool, j);
    pool_print(pool);
    pool_free_all(&pool);

    // Alloc past capacity
    {
        Pool pool = pool_init(sizeof(int), 3);
        pool_print(pool);
        int *i1 = pool_alloc(&pool);
        int *i2 = pool_alloc(&pool);
        int *i3 = pool_alloc(&pool);
        pool_print(pool);
        int *i4 = pool_alloc(&pool);
        pool_print(pool);
        int *i5 = pool_alloc(&pool);
        pool_print(pool);
        *i1 = 1; *i2 = 2; *i3 = 3; *i4 = 4; *i5 = 5;
        pool_free_all(&pool);
    }

    // Free first
    {
    }

    // Free last
    {
    }

    // Free in the middle
    {
    }

    return 0;
}
