#include "gc_core.h"

struct Block heap[HEAP_SIZE];
int process_stack[STACK_SIZE];
int stack_top = -1;
int global_roots[GLOBAL_ROOTS_SIZE];
int global_root_count = 0;

void init_heap() {
    for(int i = 0; i < HEAP_SIZE; i++) {
        heap[i].allocated = 0;
        heap[i].marked = 0;
        heap[i].ref_count = 0;
        for(int j = 0; j < MAX_REFS; j++) {
            heap[i].references[j] = -1;
        }
    }
    
    for(int i = 0; i < GLOBAL_ROOTS_SIZE; i++) {
        global_roots[i] = -1;
    }
    global_root_count = 0;
}

int allocate_blocks(int count) {
    int allocated = 0;
    for(int i = 0; i < HEAP_SIZE && allocated < count; i++) {
        if(!heap[i].allocated) {
            heap[i].allocated = 1;
            heap[i].ref_count = 0;
            for(int j = 0; j < MAX_REFS; j++) {
                heap[i].references[j] = -1;
            }
            allocated++;
        }
    }
    return allocated;
}

int push_reference_core(int index) {
    if(stack_top == STACK_SIZE - 1) return -1;
    if(index < 0 || index >= HEAP_SIZE || !heap[index].allocated) return -2;
    process_stack[++stack_top] = index;
    return 0;
}

int pop_reference_core() {
    if(stack_top == -1) return 0;
    stack_top--;
    return 1;
}

/* ---- Reference Management ---- */

int add_reference(int from, int to) {
    if(from < 0 || from >= HEAP_SIZE || !heap[from].allocated) return -1;
    if(to < 0 || to >= HEAP_SIZE || !heap[to].allocated) return -2;
    if(heap[from].ref_count >= MAX_REFS) return -3;
    
    // Check if reference already exists
    for(int i = 0; i < heap[from].ref_count; i++) {
        if(heap[from].references[i] == to) return -4;
    }
    
    heap[from].references[heap[from].ref_count++] = to;
    return 0;
}

int remove_reference(int from, int to) {
    if(from < 0 || from >= HEAP_SIZE || !heap[from].allocated) return -1;
    
    for(int i = 0; i < heap[from].ref_count; i++) {
        if(heap[from].references[i] == to) {
            // Shift remaining references
            for(int j = i; j < heap[from].ref_count - 1; j++) {
                heap[from].references[j] = heap[from].references[j + 1];
            }
            heap[from].references[--heap[from].ref_count] = -1;
            return 0;
        }
    }
    return -2;
}

/* ---- Global Root Management ---- */

int add_global_root(int index) {
    if(global_root_count >= GLOBAL_ROOTS_SIZE) return -1;
    if(index < 0 || index >= HEAP_SIZE || !heap[index].allocated) return -2;
    
    // Check if already in global roots
    for(int i = 0; i < global_root_count; i++) {
        if(global_roots[i] == index) return -3;
    }
    
    global_roots[global_root_count++] = index;
    return 0;
}

int remove_global_root(int index) {
    for(int i = 0; i < global_root_count; i++) {
        if(global_roots[i] == index) {
            // Shift remaining roots
            for(int j = i; j < global_root_count - 1; j++) {
                global_roots[j] = global_roots[j + 1];
            }
            global_roots[--global_root_count] = -1;
            return 0;
        }
    }
    return -1;
}

/* ---- GC - RECURSIVE MARKING ---- */

static void mark(int index) {
    if(index < 0 || index >= HEAP_SIZE) return;
    
    // Skip if not allocated or already marked (prevents infinite loops in cycles)
    if(!heap[index].allocated || heap[index].marked) return;
    
    // Mark this block as reachable
    heap[index].marked = 1;
    
    // RECURSIVE: Follow all references
    for(int i = 0; i < heap[index].ref_count; i++) {
        int ref_index = heap[index].references[i];
        if(ref_index >= 0) {
            mark(ref_index);  // Recursive call - follows reference chains
        }
    }
}

void mark_phase() {
    // Mark from process stack
    for(int i = 0; i <= stack_top; i++)
        mark(process_stack[i]);
    
    // Mark from global roots
    for(int i = 0; i < global_root_count; i++)
        mark(global_roots[i]);
}

void sweep_phase() {
    for(int i = 0; i < HEAP_SIZE; i++) {
        if(heap[i].allocated && !heap[i].marked) {
            heap[i].allocated = 0;
            heap[i].ref_count = 0;
            for(int j = 0; j < MAX_REFS; j++) {
                heap[i].references[j] = -1;
            }
        }
    }
}

void clear_marks() {
    for(int i = 0; i < HEAP_SIZE; i++)
        heap[i].marked = 0;
}

void run_gc_core() {
    mark_phase();
    sweep_phase();
    clear_marks();
}
