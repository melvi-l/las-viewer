#ifndef BASE_H
#define BASE_H

#ifndef _GNU_SOURCE
    #define _GNU_SOURCE
#endif

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef float f32;
typedef double f64;

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) < (b)) ? (b) : (a))
#define SIGN(i) ((i) > 0) - ((i) < 0)
#define CLAMP(x, lo, hi) (MAX((lo), MIN((x), (hi))))

#define B_FMT(b) ((b)) ? "true" : "false"

#define ll_push(f, l, n)                          \
    ((f) == 0) ? ((f) = (l) = (n), (n)->next = 0) \
               : ((l)->next = (n), (l) = (n), (n)->next = 0)

#define KiB(n) ((u64)(n) << 10)
#define MiB(n) ((u64)(n) << 20)
#define GiB(n) ((u64)(n) << 30)

#define NEVER(cond) ((cond) ? (assert(0), 1) : 0)
#define ALWAYS(cond) ((cond) ? 1 : (assert(0), 0))

// @log
#ifndef LOG_MODULE
    #define LOG_MODULE "GLOBAL"
#endif

#define LOG(fmt, ...) printf("[" LOG_MODULE "] " fmt "\n", ##__VA_ARGS__)

#define TIME_BLOCK(label, expr)                                        \
    do {                                                               \
        double _t = glfwGetTime();                                     \
        expr;                                                          \
        printf("%s: %.3f ms\n", label, (glfwGetTime() - _t) * 1000.0); \
    } while (0)

// @arena
#define ARENA_DEFAULT_BLOCK_SIZE KiB(4)
#define ARENA_DEFAULT_ALIGNMENT 8

typedef struct _ArenaBlock {
    struct _ArenaBlock *next;
    size_t size;
    size_t used;
} ArenaBlock;
#define ARENA_BLOCK_DATA(b) ((u8 *)((b) + 1))

typedef struct {
    char *debug_name;
    ArenaBlock *first;
    ArenaBlock *current;
    size_t block_size;
    size_t total_allocated;
    size_t total_used;
} Arena;

static inline size_t align_up(size_t value, size_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

static inline ArenaBlock *arena_block_create(size_t min_size) {
    assert(min_size > 0);
    ArenaBlock *block = (ArenaBlock *)malloc(sizeof(ArenaBlock) + min_size);
    if (!block) {
        perror("arena block creation");
        abort();
    }
    block->size = min_size;
    block->used = 0;
    block->next = NULL;
    return block;
}

Arena *arena_create(size_t block_size);

void arena_destroy(Arena *arena);

void *arena_alloc(Arena *arena, size_t size);

void *arena_alloc_zero(Arena *arena, size_t count, size_t size);

// Reset arena for reuse (keeps memory)
void arena_reset(Arena *arena);

// Free all blocks except the first
void arena_clear(Arena *arena);

typedef struct {
    Arena *arena;
    ArenaBlock *saved_block;
    size_t saved_used;
} ArenaTemp;

ArenaTemp arena_temp_begin(Arena *arena);
void arena_temp_end(ArenaTemp temp);

static inline bool arena_try_stitch(Arena *arena, void *ptr, u64 size, u64 grow) {
    ArenaBlock *block = arena->current;

    u8 *ptr_end = (u8 *)ptr + size;

    u8 *block_end = ARENA_BLOCK_DATA(block) + block->used;

    if (ptr_end != block_end)
        return false;

    if (block->used + grow > block->size)
        return false;

    block->used += grow;
    arena->total_used += grow;

    return true;
}

#define ARENA_PUSH_STRUCT(arena, type) \
    (type *)arena_alloc_zero(arena, 1, sizeof(type))
#define ARENA_PUSH_ARRAY(arena, count, type) \
    (type *)arena_alloc_zero(arena, count, sizeof(type))

// @utils
typedef struct Size {
    u32 width, height;
} Size;

// @str
typedef struct {
    u8 *data;
    u64 length;
} Str;

static inline Str S(const char *cstr) {
    return Str{(u8 *)cstr, (u64)strlen(cstr)};
}
static inline Str S_line(const char *cstr) {
    i32 len = (i32)strlen(cstr);
    if (cstr[len - 1] == '\n') {
        len--;
    }
    return Str{(u8 *)cstr, (u64)len};
}

static inline void str_to_cstr(Str str, char *out) {
    for (u64 i = 0; i < str.length; i++) {
        *out = (char)str.data[i];
        out++;
    }
    *out = 0;
}
static inline Str str_from(Str base, i32 start) {
    if (start < 0)
        start = 0;
    if (start > (i32)base.length)
        start = (i32)base.length;
    return Str{base.data + start, base.length - (u64)start};
}

static inline Str str_from_to(Str base, i32 start, i32 end) {
    if (start < 0)
        start = 0;
    if (start > (i32)base.length)
        start = (i32)base.length;

    if (end < 0)
        end = (i32)(base.length + (u64)end);
    if (end < 0)
        end = 0;
    if (end > (i32)base.length)
        end = (i32)base.length;

    if (end < start)
        end = start;

    return Str{base.data + start, (u64)(end - start)};
}

__attribute__((unused)) static Str str_copy(Arena *arena, const char *cstr) {
    assert(arena);

    u64 len = (u64)strlen(cstr);
    u8 *dst = ARENA_PUSH_ARRAY(arena, len, u8);
    if (len)
        memcpy(dst, cstr, (size_t)len);
    return Str{dst, len};
}

__attribute__((unused)) static Str str_copy_str(Arena *arena, Str s) {
    assert(arena);

    u8 *dst = ARENA_PUSH_ARRAY(arena, s.length, u8);
    if (s.length)
        memcpy(dst, s.data, (size_t)s.length);
    return Str{dst, s.length};
}

__attribute__((unused)) static Str str_format(Arena *arena, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    int needed = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);

    if (needed < 0) {
        // maybe return empty str
        abort();
    }

    u8 *cstr = ARENA_PUSH_ARRAY(arena, (size_t)needed + 1, u8);

    va_start(ap, fmt);
    int written = vsnprintf((char *)cstr, (size_t)needed + 1, fmt, ap);
    va_end(ap);

    if (written != needed) {
        // if not abort -> pop cstr from arena
        abort();
    }

    return Str{cstr, (u64)written};
}

static inline bool str_cmp(Str a, Str b) {
    return ((a.length == b.length) && memcmp(a.data, b.data, a.length) == 0);
}

static inline bool str_cmp_cstr(Str a, const char *b) {
    return str_cmp(a, S(b));
}

#define STR_FMT(str) (int)((str).length), (str).data
#define STR_DEBUG(s) \
    printf("len: %lu -- content: %.*s\n", (s).length, STR_FMT(s))
#define STR_RAYFMT(str) TextSubtext((char *)(str.data), 0, (int)(str.length))

// @strbuilder
typedef struct {
    Str str;
    u64 capacity;
} StrBuilder;

static inline void str_builder_grow(Arena *arena, StrBuilder *builder, u64 new_capacity) {
    u64 grow = new_capacity - builder->capacity;
    if (arena_try_stitch(arena, builder->str.data, builder->capacity, grow)) {
        builder->capacity += grow;
        return;
    }

    u8 *new_value = ARENA_PUSH_ARRAY(arena, builder->capacity + grow, u8);
    memcpy(new_value, builder->str.data, builder->str.length);
    builder->str.data = new_value;
    builder->capacity += grow;
}

static inline Str str_builder_push(Arena *arena, StrBuilder *builder, Str str) {
    u64 length = builder->str.length + str.length;

    if (length > builder->capacity) {
        str_builder_grow(arena, builder, (builder->capacity + str.length) * 2);
    }

    memcpy(builder->str.data + builder->str.length, str.data, str.length);
    builder->str.length = length;
    return builder->str;
}

#define str_builder_push_data(arena, builder, data, size) \
    str_builder_push(arena, builder, Str{(u8 *)data, (u64)size})

#define str_builder_push_array(arena, builder, ptr, count) \
    str_builder_push_data(arena, builder, ptr, sizeof(*(ptr)) * (count))

#define str_builder_push_struct(arena, builder, ptr) \
    str_builder_push_array(arena, builder, ptr, 1)

static inline void str_print_hex(Str *str) {
    for (u64 i = 0; i < str->length; i += 16) {
        printf("%08llX: ", (unsigned long long)i);

        for (u64 j = 0; j < 16; j++) {
            if (i + j < str->length)
                printf("%02X ", str->data[i + j]);
            else
                printf("   ");
        }

        printf("\n");
    }
}
#define ANSI_RESET "\x1b[0m"
#define ANSI_GRAY "\x1b[90m"
#define ANSI_HIGHLIGHT "\x1b[41;97m"
void str_builder_hexdump_at(Str *str, u64 pos);

static inline Str str_builder_push_str(Arena *arena, StrBuilder *builder, Str *str) {
    str_builder_push_struct(arena, builder, &str->length);
    return str_builder_push(arena, builder, *str);
}

static inline void str_builder_print_char(StrBuilder *builder) {
    for (u64 i = 0; i < builder->str.length; i += 16) {
        for (u64 j = 0; j < 16 && i + j < builder->str.length; j++) {
            u8 c = builder->str.data[i + j];
            printf("%c", (c >= 32 && c < 127) ? c : '.');
        }
        printf("\n");
    }
}

// @deserialized
static inline u64 str_deserialized(Str str, u64 off, void *read_dst, u64 read_size, u64 granularity) {
    u64 byte_left = str.length - MIN(off, str.length);
    u64 actually_readable_size = MIN(read_size, byte_left);
    u64 legally_readable_size =
        actually_readable_size - actually_readable_size % granularity;
    if (legally_readable_size > 0) {
        memcpy(read_dst, str.data + off, legally_readable_size);
    }
    return legally_readable_size;
}

#define str_deserialized_array(string, off, ptr, count) \
    str_deserialized((string), (off), (ptr), sizeof(*(ptr)) * (count), sizeof(*(ptr)))

#define str_deserialized_struct(string, off, ptr) \
    str_deserialized_array(string, off, ptr, 1)

static inline u64 str_deserialized_str(Arena *arena, Str string, u64 off, Str *str) {
    u64 _off = off;
    _off += str_deserialized_struct(string, _off, &str->length);
    str->data = ARENA_PUSH_ARRAY(arena, str->length, u8);
    _off += str_deserialized_array(string, _off, str->data, str->length);
    return _off - off;
}

// @ring
static inline u64 read_ring(u8 *ring, u64 ring_position, u64 ring_size, u8 *data, u64 size) {
    u64 ring_offset = ring_position % ring_size;
    u64 count_before_split = MIN(size, ring_size - ring_offset);
    u64 count_after_split = size - count_before_split;
    memcpy(data, ring + ring_offset, count_before_split);
    memcpy(data + count_before_split, ring, count_after_split);
    return size;
}
#define read_ring_struct(ring, ring_position, ring_size, ptr) \
    read_ring(ring, ring_position, ring_size, ptr, sizeof(ptr))
static inline u64 write_ring(u8 *ring, u64 ring_position, u64 ring_size, u8 *data, u64 size) {
    assert(size <= ring_size);
    u64 ring_offset = ring_position % ring_size;
    u64 count_before_split = MIN(size, ring_size - ring_offset);
    u64 count_after_split = size - count_before_split;
    memcpy(ring + ring_offset, data, count_before_split);
    memcpy(ring, data + count_before_split, count_after_split);
    return size;
}
#define write_ring_struct(ring, ring_position, ring_size, ptr) \
    write_ring(ring, ring_position, ring_size, ptr, sizeof(ptr))

// @list
#define DECLARE_LIST_TYPE(T, Prefix)                                       \
                                                                           \
    typedef struct Prefix##Node {                                          \
        struct Prefix##Node *next;                                         \
        T value;                                                           \
    } Prefix##Node;                                                        \
                                                                           \
    typedef struct {                                                       \
        Prefix##Node *first;                                               \
        Prefix##Node *last;                                                \
        u64 count;                                                         \
    } Prefix##List;                                                        \
                                                                           \
    static inline T *Prefix##List_push(Arena *arena, Prefix##List *list) { \
        Prefix##Node *node = ARENA_PUSH_STRUCT(arena, Prefix##Node);       \
        node->next = NULL;                                                 \
                                                                           \
        if (list->last) {                                                  \
            list->last->next = node;                                       \
        } else {                                                           \
            list->first = node;                                            \
        }                                                                  \
                                                                           \
        list->last = node;                                                 \
        list->count++;                                                     \
                                                                           \
        return &node->value;                                               \
    }

f64 now_milliseconds();

#if true
Arena *arena_create(size_t block_size) {
    Arena *arena = (Arena *)malloc(sizeof(Arena));
    assert(arena != NULL);

    ArenaBlock *block = arena_block_create(block_size);

    arena->first = block;
    arena->current = block;
    arena->block_size = block_size;
    arena->total_allocated = block_size;
    arena->total_used = 0;

    return arena;
}

void arena_destroy(Arena *arena) {
    assert(arena != NULL);
    ArenaBlock *block = arena->first;
    while (block) {
        ArenaBlock *next = block->next;
        free(block);
        block = next;
    }

    free(arena);
}

void *arena_alloc(Arena *arena, size_t size) {
    assert(arena != NULL);
    assert(size != 0);
    ArenaBlock *block = arena->current;

    size_t align_used = align_up(block->used, ARENA_DEFAULT_ALIGNMENT);
    size_t new_end = align_used + size;
    if (new_end <= block->size) {
        void *ptr = ARENA_BLOCK_DATA(block) + align_used;
        arena->total_used += new_end - block->used;
        block->used = new_end;
        return ptr;
    }

    size_t required_size = align_up(size, ARENA_DEFAULT_ALIGNMENT);
    ArenaBlock *new_block;
    if (block->next && block->next->size >= required_size) {
        new_block = block->next;
    } else {
        // need a new block
        size_t new_block_size = required_size;
        if (new_block_size <= arena->block_size) {
            new_block_size = arena->block_size;
        }
        new_block = arena_block_create(new_block_size);
        new_block->next = block->next;
        block->next = new_block;
        arena->total_allocated += new_block->size;
    }

    arena->current = new_block;

    void *ptr = ARENA_BLOCK_DATA(new_block);
    new_block->used += size;
    arena->total_used += size;
    return ptr;
}

void *arena_alloc_zero(Arena *arena, size_t count, size_t size) {
    assert(arena != NULL);

    size_t total = count * size;
    void *ptr = arena_alloc(arena, total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void arena_reset(Arena *arena) {
    assert(arena != NULL);

    ArenaBlock *b = arena->first;
    while (b) {
        b->used = 0;
        b = b->next;
    }

    arena->total_used = 0;
    arena->current = arena->first;
}

void arena_clear(Arena *arena) {
    assert(arena != NULL);

    ArenaBlock *b = arena->first->next;
    while (b) {
        ArenaBlock *next = b->next;
        free(b);
        b = next;
    }

    arena->first->used = 0;
    arena->first->next = NULL;

    arena->total_used = 0;
    arena->current = arena->first;
    arena->total_allocated = arena->first->size;
}

ArenaTemp arena_temp_begin(Arena *arena) {
    assert(arena != NULL);
    return ArenaTemp{.arena = arena,
                     .saved_block = arena->current,
                     .saved_used = arena->current->used};
}

void arena_temp_end(ArenaTemp temp) {
    Arena *a = temp.arena;

    ArenaBlock *b = temp.saved_block->next;
    while (b) {
        a->total_used -= b->used;
        b->used = 0;
        b = b->next;
    }

    a->total_used -= (temp.saved_block->used - temp.saved_used);
    temp.saved_block->used = temp.saved_used;
    a->current = temp.saved_block;
}

void str_builder_hexdump_at(Str *str, u64 pos) {
    for (u64 i = 0; i < str->length; i += 16) {
        printf("%08llX: ", (unsigned long long)i);

        for (u64 j = 0; j < 16; j++) {
            u64 idx = i + j;

            if (idx < str->length) {
                if (idx < pos) {
                    printf(ANSI_GRAY "%02X " ANSI_RESET, str->data[idx]);
                } else if (idx == pos) {
                    printf(ANSI_HIGHLIGHT "%02X " ANSI_RESET, str->data[idx]);
                } else {
                    printf("%02X ", str->data[idx]);
                }
            } else {
                printf("   ");
            }
        }

        printf("\n");
    }
}

f64 now_milliseconds() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (f64)ts.tv_sec * 1000.0 + (f64)ts.tv_nsec / 1000000.0;
}

// @file
bool read_file(Arena *arena, Str path, Str *out) {
    u64 cstr_size = path.length + 1;
    char *cstr = (char *)malloc(cstr_size);
    if (!cstr) {
        fprintf(stderr, "Failed to allocate path buffer\n");
        return false;
    }
    str_to_cstr(path, cstr);
    FILE *file = fopen(cstr, "rb");
    free(cstr);

    if (file == NULL) {
        fprintf(stderr, "Failed to open shader file %*s\n", STR_FMT(path));
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fprintf(stderr, "Failed to seek shader file %*s\n", STR_FMT(path));
        fclose(file);
        return false;
    }

    long file_size = ftell(file);

    if (file_size < 0) {
        fprintf(stderr, "Failed to get shader file size: %*s\n", STR_FMT(path));
        fclose(file);
        return false;
    }

    rewind(file);

    u8 *buffer = ARENA_PUSH_ARRAY(arena, (size_t)file_size, u8);

    size_t read_size = fread(buffer, 1, (size_t)file_size, file);

    fclose(file);

    if (read_size != (size_t)file_size) {
        fprintf(stderr, "Failed to read shader file: %*s\n", STR_FMT(path));
        return false;
    }

    out->length = (u64)file_size;
    out->data = buffer;

    return true;
}

// @timer
typedef struct {
    f64 last_ms;
    f64 interval_ms;
} Timer;

bool timer_tick(Timer *timer) {
    f64 now_ms = now_milliseconds();

    if (timer->last_ms == 0.0) {
        timer->last_ms = now_ms;
        return false;
    }

    if (now_ms - timer->last_ms >= timer->interval_ms) {
        timer->last_ms = now_ms;
        return true;
    }

    return false;
}

#endif // BASE_IMPLEMENTATION

// @math

/* hmm copy basically
 * angle are turn based
 * matrices are column-major */

// determine base math lib -> just math.h for now
#define MM_USE_STD
#ifdef MM_USE_STD
    #include <math.h>
    #define MM_TURN_TO_RAD(turn) (turn * 2 * (f32)M_PI)
    #define MM_DEG_TO_TURN(deg) (deg / 360)
    #define MM_TAN(x) (tanf(MM_TURN_TO_RAD(x)))
    #define MM_COS(x) (cosf(MM_TURN_TO_RAD(x)))
    #define MM_SIN(x) (sinf(MM_TURN_TO_RAD(x)))
    #define MM_SQRT sqrtf
    #define MM_IS_FINITE isfinite
#endif

// determine simd usage
#ifndef MM_FORCE_NO_SIMD
    #ifdef _MSC_VER /* MSVC supports SSE in amd64 mode or _M_IX86_FP >= 1 (2 means SSE2) */
        #if defined(_M_AMD64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
            #define MM_USE_SIMD_SSE 1
        #endif
    #else              /* not MSVC, probably GCC, clang, icc or something that doesn't support SSE anyway */
        #ifdef __SSE__ /* they #define __SSE__ if it's supported */
            #define MM_USE_SIMD_SSE 1
        #endif /*  __SSE__ */
    #endif     /* not _MSC_VER */
    #ifdef __ARM_NEON
        #define MM_USE_SIMD_NEON 1
    #endif /* NEON Supported */
#endif     /* #ifndef MM_FORCE_NO_SIMD */
// import
#ifdef MM_USE_SIMD_SSE
    #include <xmmintrin.h>
#endif
#ifdef HANDMADE_MATH__USE_NEON
    #include <arm_neon.h>
#endif

// anonymous structs in unions: supported by all target compilers, but not ISO C++
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wpedantic"
#endif

typedef union m_vec2 {
    struct {
        f32 x, y;
    };
    struct {
        f32 u, v;
    };
    struct {
        f32 width, height;
    };
    f32 element[2];
} m_vec2;

typedef union m_vec3 {
    struct {
        f32 x, y, z;
    };
    struct {
        f32 u, v, w;
    };
    struct {
        f32 r, g, b;
    };
    f32 elements[3];
} m_vec3;

typedef union m_vec4 {
    struct {
        union {
            struct {
                f32 x, y, z;
            };
            m_vec3 xyz;
        };
        f32 w;
    };
    struct {
        union {
            struct {
                f32 r, g, b;
            };
            m_vec3 rgb;
        };
        f32 a;
    };

    f32 element[4];

#ifdef MM_USE_SIMD_SSE
    __m128 SSE;
#endif
#ifdef MM_USE_SIMD_NEON
    f3232x4_t NEON;
#endif
} m_vec4;

#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif

typedef union m_mat4 {
    f32 elements[4][4];
    m_vec4 columns[4];
} m_mat4;

static inline f32 m_sqrt(f32 f) {
    f32 result;
#ifdef MM_USE_SIMD_SSE
    __m128 in = _mm_set_ss(f);
    __m128 out = _mm_sqrt_ss(in);
    result = _mm_cvtss_f32(out);
#elif defined(MM_USE_SIMD_NEON)
    f3232x4_t in = vdupq_n_f32(f);
    f3232x4_t out = vsqrtq_f32(in);
    result = vgetq_lane_f32(out, 0);
#else
    result = MM_SQRT(f);
#endif
    return result;
}

static inline f32 m_inv_sqrt(f32 f) {
    f32 result;
    result = 1.0f / m_sqrt(f);
    return result;
}

static inline m_vec3 m_add_v3(m_vec3 left, m_vec3 right) {
    m_vec3 result;
    result.x = left.x + right.x;
    result.y = left.y + right.y;
    result.z = left.z + right.z;
    return result;
}

static inline m_vec3 m_sub_v3(m_vec3 left, m_vec3 right) {
    m_vec3 result;
    result.x = left.x - right.x;
    result.y = left.y - right.y;
    result.z = left.z - right.z;
    return result;
}

static inline m_vec4 m_add_v4(m_vec4 left, m_vec4 rigth) {
    m_vec4 result;

#ifdef MM_USE_SIMD_SSE
    result.SSE = _mm_add_ps(left.SSE, rigth.SSE);
#elif defined(MM_USE_SIMD_NEON)
    result.NEON = vaddq_f32(left.NEON, right.NEON);
#else
    result.X = left.x + right.x;
    result.Y = left.y + right.y;
    result.Z = left.z + right.z;
    result.W = left.w + right.w;
#endif

    return result;
}

static inline m_vec3 m_scamul_v3f(m_vec3 vec3, f32 f) {
    m_vec3 result;
    result.x = vec3.x * f;
    result.y = vec3.y * f;
    result.z = vec3.z * f;
    return result;
}

static inline m_vec3 m_mul_v3(m_vec3 left, m_vec3 right) {
    m_vec3 result;
    result.x = left.x * right.x;
    result.y = left.y * right.y;
    result.z = left.z * right.z;
    return result;
}

static inline f32 m_dot_v3(m_vec3 left, m_vec3 right) {
    return (left.x * right.x) + (left.y * right.y) + (left.z * right.z);
}

static inline m_vec3 m_cross_v3(m_vec3 left, m_vec3 right) {
    m_vec3 result;
    result.x = (left.y * right.z) - (left.z * right.y);
    result.y = (left.z * right.x) - (left.x * right.z);
    result.z = (left.x * right.y) - (left.y * right.x);
    return result;
}

static inline m_vec3 m_norm_v3(m_vec3 vec3) {
    return m_scamul_v3f(vec3, m_inv_sqrt(m_dot_v3(vec3, vec3)));
}

static inline m_vec4 m_v4_v3(m_vec3 vector, f32 w) {
    m_vec4 result;

#ifdef MM_USE_SIMD_SSE
    result.SSE = _mm_setr_ps(vector.x, vector.y, vector.z, w);
#elif defined(MM_USE_SIMD_NEON)
    float32x4_t v = {vector.x, vector.y, vector.z, w};
    result.NEON = v;
#else
    result.xyz = vector;
    result.w = w;
#endif

    return result;
}

static inline m_vec4 m_linear_combine_m4_v4(m_mat4 mat4, m_vec4 vec4) {
    m_vec4 result;
#ifdef MM_USE_SIMD_SSE
    result.SSE = _mm_mul_ps(_mm_shuffle_ps(vec4.SSE, vec4.SSE, 0x00), mat4.columns[0].SSE);
    result.SSE = _mm_add_ps(result.SSE, _mm_mul_ps(_mm_shuffle_ps(vec4.SSE, vec4.SSE, 0x55), mat4.columns[1].SSE));
    result.SSE = _mm_add_ps(result.SSE, _mm_mul_ps(_mm_shuffle_ps(vec4.SSE, vec4.SSE, 0xaa), mat4.columns[2].SSE));
    result.SSE = _mm_add_ps(result.SSE, _mm_mul_ps(_mm_shuffle_ps(vec4.SSE, vec4.SSE, 0xff), mat4.columns[3].SSE));
#elif defined(MM_USE_SIMD_NEON)
    result.NEON = vmulq_laneq_f32(mat4.columns[0].NEON, vec4.NEON, 0);
    result.NEON = vfmaq_laneq_f32(result.NEON, mat4.columns[1].NEON, vec4.NEON, 1);
    result.NEON = vfmaq_laneq_f32(result.NEON, mat4.columns[2].NEON, vec4.NEON, 2);
    result.NEON = vfmaq_laneq_f32(result.NEON, mat4.columns[3].NEON, vec4.NEON, 3);
#else
    result.x = vec4.elements[0] * mat4.columns[0].x;
    result.y = vec4.elements[0] * mat4.columns[0].y;
    result.z = vec4.elements[0] * mat4.columns[0].z;
    result.w = vec4.elements[0] * mat4.columns[0].w;

    result.x += vec4.elements[1] * mat4.columns[1].x;
    result.y += vec4.elements[1] * mat4.columns[1].y;
    result.z += vec4.elements[1] * mat4.columns[1].z;
    result.w += vec4.elements[1] * mat4.columns[1].w;

    result.x += vec4.elements[2] * mat4.columns[2].x;
    result.y += vec4.elements[2] * mat4.columns[2].y;
    result.z += vec4.elements[2] * mat4.columns[2].z;
    result.w += vec4.elements[2] * mat4.columns[2].w;

    result.x += vec4.elements[3] * mat4.columns[3].x;
    result.y += vec4.elements[3] * mat4.columns[3].y;
    result.z += vec4.elements[3] * mat4.columns[3].z;
    result.w += vec4.elements[3] * mat4.columns[3].w;
#endif

    return result;
}

static inline m_mat4 m_add_mat4(m_mat4 left, m_mat4 right) {
    m_mat4 result;

    result.columns[0] = m_add_v4(left.columns[0], right.columns[0]);
    result.columns[1] = m_add_v4(left.columns[1], right.columns[1]);
    result.columns[2] = m_add_v4(left.columns[2], right.columns[2]);
    result.columns[3] = m_add_v4(left.columns[3], right.columns[3]);

    return result;
}

static inline m_mat4 m_mul_mat4(m_mat4 left, m_mat4 right) {
    m_mat4 result;

    result.columns[0] = m_linear_combine_m4_v4(left, right.columns[0]);
    result.columns[1] = m_linear_combine_m4_v4(left, right.columns[1]);
    result.columns[2] = m_linear_combine_m4_v4(left, right.columns[2]);
    result.columns[3] = m_linear_combine_m4_v4(left, right.columns[3]);

    return result;
}

static inline m_mat4 m_transpose_m4(m_mat4 matrix) {
    m_mat4 result;
#ifdef MM_USE_SIMD_SSE
    result = matrix;
    _MM_TRANSPOSE4_PS(result.columns[0].SSE, result.columns[1].SSE, result.columns[2].SSE, result.columns[3].SSE);
#elif defined(MM_USE_SIMD_NEON)
    float32x4x4_t transposed = vld4q_f32((f32 *)matrix.columns);
    result.columns[0].NEON = transposed.val[0];
    result.columns[1].NEON = transposed.val[1];
    result.columns[2].NEON = transposed.val[2];
    result.columns[3].NEON = transposed.val[3];
#else
    result.elements[0][0] = matrix.elements[0][0];
    result.elements[0][1] = matrix.elements[1][0];
    result.elements[0][2] = matrix.elements[2][0];
    result.elements[0][3] = matrix.elements[3][0];
    result.elements[1][0] = matrix.elements[0][1];
    result.elements[1][1] = matrix.elements[1][1];
    result.elements[1][2] = matrix.elements[2][1];
    result.elements[1][3] = matrix.elements[3][1];
    result.elements[2][0] = matrix.elements[0][2];
    result.elements[2][1] = matrix.elements[1][2];
    result.elements[2][2] = matrix.elements[2][2];
    result.elements[2][3] = matrix.elements[3][2];
    result.elements[3][0] = matrix.elements[0][3];
    result.elements[3][1] = matrix.elements[1][3];
    result.elements[3][2] = matrix.elements[2][3];
    result.elements[3][3] = matrix.elements[3][3];
#endif
    return result;
}

static inline m_mat4 m_inv_m4(m_mat4 matrix) {
    m_vec3 c01 = m_cross_v3(matrix.columns[0].xyz, matrix.columns[1].xyz);
    m_vec3 c23 = m_cross_v3(matrix.columns[2].xyz, matrix.columns[3].xyz);
    m_vec3 b10 = m_sub_v3(m_scamul_v3f(matrix.columns[0].xyz, matrix.columns[1].w), m_scamul_v3f(matrix.columns[1].xyz, matrix.columns[0].w));
    m_vec3 b32 = m_sub_v3(m_scamul_v3f(matrix.columns[2].xyz, matrix.columns[3].w), m_scamul_v3f(matrix.columns[3].xyz, matrix.columns[2].w));

    float invdeterminant = 1.0f / (m_dot_v3(c01, b32) + m_dot_v3(c23, b10));
    c01 = m_scamul_v3f(c01, invdeterminant);
    c23 = m_scamul_v3f(c23, invdeterminant);
    b10 = m_scamul_v3f(b10, invdeterminant);
    b32 = m_scamul_v3f(b32, invdeterminant);

    m_mat4 result;
    result.columns[0] = m_v4_v3(m_add_v3(m_cross_v3(matrix.columns[1].xyz, b32), m_scamul_v3f(c23, matrix.columns[1].w)), -m_dot_v3(matrix.columns[1].xyz, c23));
    result.columns[1] = m_v4_v3(m_sub_v3(m_cross_v3(b32, matrix.columns[0].xyz), m_scamul_v3f(c23, matrix.columns[0].w)), +m_dot_v3(matrix.columns[0].xyz, c23));
    result.columns[2] = m_v4_v3(m_add_v3(m_cross_v3(matrix.columns[3].xyz, b10), m_scamul_v3f(c01, matrix.columns[3].w)), -m_dot_v3(matrix.columns[3].xyz, c01));
    result.columns[3] = m_v4_v3(m_sub_v3(m_cross_v3(b10, matrix.columns[2].xyz), m_scamul_v3f(c01, matrix.columns[2].w)), +m_dot_v3(matrix.columns[2].xyz, c01));

    return m_transpose_m4(result);
}

static inline m_mat4 m_look_at(m_vec3 eye, m_vec3 center, m_vec3 up) {
    m_vec3 f = m_norm_v3(m_sub_v3(center, eye));
    m_vec3 s = m_norm_v3(m_cross_v3(f, up));
    m_vec3 u = m_cross_v3(s, f);
    m_mat4 result;

    result.columns[0] = m_vec4{s.x, u.x, -f.x, 0.0f};
    result.columns[1] = m_vec4{s.y, u.y, -f.y, 0.0f};
    result.columns[2] = m_vec4{s.z, u.z, -f.z, 0.0f};
    result.columns[3] = m_vec4{-m_dot_v3(s, eye), -m_dot_v3(u, eye), m_dot_v3(f, eye), 1.0f};

    return result;
}

/* right-handed ; zero to one */
static inline m_mat4 m_perspective_m4(f32 fov_deg, f32 aspect_ratio, f32 near, f32 far) {
    m_mat4 result = {0};

    f32 cotan = 1.0f / MM_TAN(MM_DEG_TO_TURN(fov_deg) / 2.0f);
    result.elements[0][0] = cotan / aspect_ratio;
    result.elements[1][1] = cotan;
    result.elements[2][3] = -1.0f;

    result.elements[2][2] = far / (near - far);
    result.elements[3][2] = near * far / (near - far);

    return result;
}

static inline void m_print_v2(m_vec2 vec2) {
    printf("[%.3f, %.3f]\n", vec2.x, vec2.y);
}

static inline void m_print_v3(m_vec3 vec3) {
    printf("[%.3f, %.3f, %.3f]\n", vec3.x, vec3.y, vec3.z);
}

static inline void m_print_v4(m_vec4 vec4) {
    printf("[%.3f, %.3f, %.3f, %.3f]\n", vec4.x, vec4.y, vec4.z, vec4.w);
}

static inline void m_print_m4(m_mat4 mat4) {
    printf("[%.3f, %.3f, %.3f, %.3f]\n", mat4.elements[0][0], mat4.elements[1][0], mat4.elements[2][0], mat4.elements[3][0]);
    printf("[%.3f, %.3f, %.3f, %.3f]\n", mat4.elements[0][1], mat4.elements[1][1], mat4.elements[2][1], mat4.elements[3][1]);
    printf("[%.3f, %.3f, %.3f, %.3f]\n", mat4.elements[0][2], mat4.elements[1][2], mat4.elements[2][2], mat4.elements[3][2]);
    printf("[%.3f, %.3f, %.3f, %.3f]\n", mat4.elements[0][3], mat4.elements[1][3], mat4.elements[2][3], mat4.elements[3][3]);
}

#endif // BASE_H
