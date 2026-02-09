#ifndef GC_CORE_H
#define GC_CORE_H

#define HEAP_SIZE 20
#define STACK_SIZE 20
#define MAX_REFS 5
#define GLOBAL_ROOTS_SIZE 5

struct Block {
    int allocated;
    int marked;
    int ref_count;              // Number of references this block holds
    int references[MAX_REFS];   // Array of block indices this block points to
};

extern struct Block heap[HEAP_SIZE];
extern int process_stack[STACK_SIZE];
extern int stack_top;
extern int global_roots[GLOBAL_ROOTS_SIZE];
extern int global_root_count;

void init_heap();
int allocate_blocks(int count);
int push_reference_core(int index);
int pop_reference_core();

// Reference management
int add_reference(int from, int to);
int remove_reference(int from, int to);

// Global root management
int add_global_root(int index);
int remove_global_root(int index);

// GC functions
void mark_phase();
void sweep_phase();
void clear_marks();
void run_gc_core();

#endif
