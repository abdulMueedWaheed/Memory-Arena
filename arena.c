#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ----------------------------
// MACROS
// ----------------------------

// for integer types
typedef   int8_t    i8;
typedef   int16_t   i16;
typedef   int32_t   i32;
typedef   int64_t   i64;

// for unsigned integer types
typedef   uint8_t    u8;
typedef   uint16_t   u16;
typedef   uint32_t   u32;
typedef   uint64_t   u64;

// for boolean types
typedef   i8         b8 ;
typedef   i32        b32;

// Return n many Kilo, Mega, and Giga Bytes
#define KiB(n) ((u64)(n) << 10)
#define MiB(n) ((u64)(n) << 20)
#define GiB(n) ((u64)(n) << 30)

// Use in arena functions
#define MIN(a, b) (((a) < (b) ? (a) : (b)))
#define MAX(a, b) (((a) > (b) ? (a) : (b)))
#define ALIGN_UP_Ex2(n, p) (((u64)(n) + ((u64)(p) - (1))) & (~((u64)(p) - (1))))

// Utils
#define PUSH_STRUCT(mem_arena, T) (arena_push(mem_arena, sizeof(T), false))
#define PUSH_STRUCT_NZ(mem_arena, T) (arena_push(mem_arena, sizeof(T), true))
#define PUSH_ARRAY(mem_arena, T, n) (arena_push(mem_arena, sizeof(T) * (n), false))
#define PUSH_ARRAY_NZ(mem_arena, T, n) (arena_push(mem_arena, sizeof(T) * (n), true))

typedef struct {
    u64 capacity;
    u64 pos;
} mem_arena_t;

// ----------------------------
// INTERFACE
// ----------------------------

mem_arena_t* arena_create(u64 capacity);
void arena_destroy(mem_arena_t* mem_arena);
void* arena_push(mem_arena_t* mem_arena, u64 size, b32 non_zero);
void arena_pop(mem_arena_t* mem_arena, u64 size);
void arena_pop_to(mem_arena_t* mem_arena, u64 pos);
void arena_clear(mem_arena_t* mem_arena);

#define ARENA_BASE_POS (sizeof(mem_arena_t))
#define ARENA_ALIGN (sizeof(void*))

u32 plat_get_pagesize(void);

void* plat_mem_reserve(u64 size);
b32 plat_mem_commit(void* ptr, u64 size);
b32 plat_mem_decommit(void* ptr, u64 size);
b32 plat_mem_release(void* ptr, u64 size);

int main(){
    mem_arena_t* arena = arena_create(GiB(7));
    for (int i = 0 ; i < 6; ++i) {
        arena_push(arena, GiB(1), 1);
    }
    while (true) {
        int x;
        printf("Enter: ");
        scanf("%d", &x);

        if(x) break;
    }

    arena_destroy(arena);
    return 0;
}

mem_arena_t* arena_create(u64 capacity) {
    mem_arena_t* mem_arena = (mem_arena_t*) malloc(capacity);

    mem_arena->capacity = capacity;
    mem_arena->pos = ARENA_BASE_POS;
    return mem_arena;
}

void arena_destroy(mem_arena_t* mem_arena) {
    free(mem_arena);
}

void* arena_push(mem_arena_t* mem_arena, u64 size, b32 non_zero) {
    u64 pos_aligned = ALIGN_UP_Ex2(mem_arena->pos, ARENA_ALIGN);
    u64 new_position = pos_aligned + size;

    if (new_position > mem_arena->capacity) {
        perror("Memory Arena Size too small :(\n");
        assert(0);
    }

    mem_arena->pos = new_position;
    u8* out = (u8*)mem_arena + pos_aligned;

    if(!non_zero)
        memset(out,  0, size);

    return out;
}

void arena_pop(mem_arena_t* mem_arena, u64 size) {
    size = MIN(size, mem_arena->pos - ARENA_BASE_POS);
    mem_arena->pos -= size; 
}

void arena_pop_to(mem_arena_t* mem_arena, u64 pos) {
    u64 size = pos < mem_arena->pos ? mem_arena->pos - pos : 0 ;
    arena_pop(mem_arena, size);
}

void arena_clear(mem_arena_t* mem_arena) {
    arena_pop_to(mem_arena, ARENA_BASE_POS);
}

#if defined(__linux__)

#define _DEFAULT_SOURCE

#include <unistd.h>
#include <sys/mman.h>

u32 plat_get_pagesize(void) {
    return (u32)sysconf(_SC_PAGESIZE);
}

void* plat_mem_reserve(u64 size) {
    void* out = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (out == MAP_FAILED) {
        return NULL;
    }
    return out;
}

b32 plat_mem_commit(void* ptr, u64 size) {
    i32 ret = mprotect(ptr, size, PROT_READ | PROT_WRITE);
    return ret == 0;
}

b32 plat_mem_decommit(void* ptr, u64 size) {
    i32 ret = mprotect(ptr, size, PROT_NONE);
    if (ret != 0) return false;
    ret = madvise(ptr, size, MADV_DONTNEED);
    return ret == 0;
}

b32 plat_mem_release(void* ptr, u64 size) {
    i32 ret = munmap(ptr, size);
    return ret == 0;
}

#endif