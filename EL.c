#include <stdio.h>

#define HEAP_SIZE 10
#define STACK_SIZE 5
#define MAX_REFS 5
#define GLOBAL_ROOTS_SIZE 3

struct Block {
    int allocated;
    int marked;
    int ref_count;              // Number of references this block holds
    int references[MAX_REFS];   // Array of block indices this block points to
};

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

void display_heap() {
    printf("\nHeap Status:\n");
    printf("Index | Allocated | Marked | References\n");
    printf("------|-----------|--------|------------------\n");
    for(int i = 0; i < HEAP_SIZE; i++) {
        printf("  %d   |     %d     |   %d    | ", 
                i, heap[i].allocated, heap[i].marked);
        
        if(heap[i].allocated && heap[i].ref_count > 0) {
            printf("→ [");
            for(int j = 0; j < heap[i].ref_count; j++) {
                printf("%d", heap[i].references[j]);
                if(j < heap[i].ref_count - 1) printf(", ");
            }
            printf("]");
        } else if(heap[i].allocated) {
            printf("(none)");
        } else {
            printf("-");
        }
        printf("\n");
    }
}

void display_stack() {
    printf("\nProcess Stack (Roots): ");
    if(stack_top == -1) {
        printf("Empty");
    } else {
        printf("[");
        for(int i = 0; i <= stack_top; i++) {
            printf("%d", process_stack[i]);
            if(i < stack_top) printf(", ");
        }
        printf("]");
    }
    printf("\n");
}

void display_global_roots() {
    printf("Global Roots: ");
    if(global_root_count == 0) {
        printf("Empty");
    } else {
        printf("[");
        for(int i = 0; i < global_root_count; i++) {
            printf("%d", global_roots[i]);
            if(i < global_root_count - 1) printf(", ");
        }
        printf("]");
    }
    printf("\n");
}

void display_object_graph() {
    printf("\n--- Object Graph ---\n");
    int has_objects = 0;
    
    for(int i = 0; i < HEAP_SIZE; i++) {
        if(heap[i].allocated) {
            has_objects = 1;
            
            // Check if this is a root
            int is_root = 0;
            for(int j = 0; j <= stack_top; j++) {
                if(process_stack[j] == i) {
                    is_root = 1;
                    break;
                }
            }
            if(!is_root) {
                for(int j = 0; j < global_root_count; j++) {
                    if(global_roots[j] == i) {
                        is_root = 1;
                        break;
                    }
                }
            }
            
            printf("Block[%d] %s\n", i, is_root ? "[ROOT]" : "");
            
            if(heap[i].ref_count > 0) {
                for(int j = 0; j < heap[i].ref_count; j++) {
                    printf("  └─→ Block[%d]\n", heap[i].references[j]);
                }
            }
        }
    }
    
    if(!has_objects) {
        printf("(No blocks allocated)\n");
    }
}

void allocate() {
    int count, allocated = 0;

    printf("Enter number of memory blocks to allocate: ");
    scanf("%d", &count);

    for(int i = 0; i < HEAP_SIZE && allocated < count; i++) {
        if(!heap[i].allocated) {
            heap[i].allocated = 1;
            heap[i].ref_count = 0;
            for(int j = 0; j < MAX_REFS; j++) {
                heap[i].references[j] = -1;
            }
            printf("Allocated memory block at index %d\n", i);
            allocated++;
        }
    }

    if(allocated < count) {
        printf("Heap Full! Allocation failed.\n");
    }
}

void add_reference() {
    int from, to;
    printf("Enter source block index: ");
    scanf("%d", &from);
    printf("Enter target block index: ");
    scanf("%d", &to);
    
    if(from < 0 || from >= HEAP_SIZE || !heap[from].allocated) {
        printf("Invalid source block!\n");
        return;
    }
    
    if(to < 0 || to >= HEAP_SIZE || !heap[to].allocated) {
        printf("Invalid target block!\n");
        return;
    }
    
    if(heap[from].ref_count >= MAX_REFS) {
        printf("Source block already has maximum references (%d)!\n", MAX_REFS);
        return;
    }
    
    // Check if reference already exists
    for(int i = 0; i < heap[from].ref_count; i++) {
        if(heap[from].references[i] == to) {
            printf("Reference already exists!\n");
            return;
        }
    }
    
    heap[from].references[heap[from].ref_count++] = to;
    printf("Added reference: Block[%d] → Block[%d]\n", from, to);
}

void remove_reference() {
    int from, to;
    printf("Enter source block index: ");
    scanf("%d", &from);
    printf("Enter target block index: ");
    scanf("%d", &to);
    
    if(from < 0 || from >= HEAP_SIZE || !heap[from].allocated) {
        printf("Invalid source block!\n");
        return;
    }
    
    for(int i = 0; i < heap[from].ref_count; i++) {
        if(heap[from].references[i] == to) {
            // Shift remaining references
            for(int j = i; j < heap[from].ref_count - 1; j++) {
                heap[from].references[j] = heap[from].references[j + 1];
            }
            heap[from].references[--heap[from].ref_count] = -1;
            printf("Removed reference: Block[%d] ↛ Block[%d]\n", from, to);
            return;
        }
    }
    
    printf("Reference not found!\n");
}

void push_reference() {
    int index;
    if(stack_top == STACK_SIZE - 1) {
        printf("Stack Overflow!\n");
        return;
    }
    printf("Enter heap index to reference: ");
    scanf("%d", &index);

    if(index < 0 || index >= HEAP_SIZE || !heap[index].allocated) {
        printf("Invalid heap reference!\n");
        return;
    }
    process_stack[++stack_top] = index;
    printf("Reference added to stack.\n");
}

void pop_reference() {
    if(stack_top == -1) {
        printf("Stack Underflow!\n");
        return;
    }
    printf("Reference %d removed from stack.\n", process_stack[stack_top]);
    stack_top--;
}

void add_global_root() {
    int index;
    if(global_root_count >= GLOBAL_ROOTS_SIZE) {
        printf("Global root set full!\n");
        return;
    }
    
    printf("Enter block index to add as global root: ");
    scanf("%d", &index);
    
    if(index < 0 || index >= HEAP_SIZE || !heap[index].allocated) {
        printf("Invalid block index!\n");
        return;
    }
    
    // Check if already in global roots
    for(int i = 0; i < global_root_count; i++) {
        if(global_roots[i] == index) {
            printf("Block already in global roots!\n");
            return;
        }
    }
    
    global_roots[global_root_count++] = index;
    printf("Added Block[%d] to global roots.\n", index);
}

void remove_global_root() {
    int index;
    printf("Enter block index to remove from global roots: ");
    scanf("%d", &index);
    
    for(int i = 0; i < global_root_count; i++) {
        if(global_roots[i] == index) {
            // Shift remaining roots
            for(int j = i; j < global_root_count - 1; j++) {
                global_roots[j] = global_roots[j + 1];
            }
            global_roots[--global_root_count] = -1;
            printf("Removed Block[%d] from global roots.\n", index);
            return;
        }
    }
    
    printf("Block not found in global roots!\n");
}

// RECURSIVE MARKING - Follows reference chains
void mark(int index) {
    if(index < 0 || index >= HEAP_SIZE)
        return;

    // Skip if not allocated or already marked (prevents infinite loops in cycles)
    if(!heap[index].allocated || heap[index].marked)
        return;
    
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
    printf("Marking from Process Stack...\n");
    for(int i = 0; i <= stack_top; i++) {
        printf("  Marking from root Block[%d]\n", process_stack[i]);
        mark(process_stack[i]);
    }
    
    printf("Marking from Global Roots...\n");
    for(int i = 0; i < global_root_count; i++) {
        printf("  Marking from root Block[%d]\n", global_roots[i]);
        mark(global_roots[i]);
    }
}

void sweep_phase() {
    int collected = 0;
    for(int i = 0; i < HEAP_SIZE; i++) {
        if(heap[i].allocated && !heap[i].marked) {
            heap[i].allocated = 0;
            heap[i].ref_count = 0;
            for(int j = 0; j < MAX_REFS; j++) {
                heap[i].references[j] = -1;
            }
            printf("Garbage Collected block %d\n", i);
            collected++;
        }
    }
    if(collected == 0) {
        printf("No garbage found - all allocated blocks are reachable!\n");
    }
}

void clear_marks() {
    for(int i = 0; i < HEAP_SIZE; i++) {
        heap[i].marked = 0;
    }
    printf("All marks cleared for next GC cycle.\n");
}

void run_gc() {
    printf("\n=== Running Mark & Sweep Garbage Collection ===\n");
    printf("\n---Mark Phase---\n");
    mark_phase();
    display_heap();
    printf("\n---Sweep Phase---\n");
    sweep_phase();
    display_heap();
    clear_marks();
    printf("\n=== Garbage Collection completed ===\n");
}

int main() {
    int choice;
    init_heap();

    while(1) {
        printf("\n--- OS Garbage Collection with Cyclic Reference Support ---\n");
        printf("1. Allocate Memory\n");
        printf("2. Add Reference (Block → Block)\n");
        printf("3. Remove Reference\n");
        printf("4. Push Reference (Process Stack)\n");
        printf("5. Pop Reference\n");
        printf("6. Add Global Root\n");
        printf("7. Remove Global Root\n");
        printf("8. Run Garbage Collector\n");
        printf("9. Display Heap\n");
        printf("10. Display Root Sets\n");
        printf("11. Display Object Graph\n");
        printf("12. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch(choice) {
            case 1: allocate(); break;
            case 2: add_reference(); break;
            case 3: remove_reference(); break;
            case 4: push_reference(); break;
            case 5: pop_reference(); break;
            case 6: add_global_root(); break;
            case 7: remove_global_root(); break;
            case 8: run_gc(); break;
            case 9: display_heap(); break;
            case 10: 
                display_stack();
                display_global_roots();
                break;
            case 11: display_object_graph(); break;
            case 12: return 0;
            default: printf("Invalid choice!\n");
        }
    }
}
