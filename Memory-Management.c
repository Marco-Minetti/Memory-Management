#include <stdio.h>
#include <stdlib.h>

/*

- Logical address space: 16 bits → 0 to 65535
- Address format:
    [ 8-bit PAGE NUMBER | 8-bit OFFSET ]

- Page size = 256 bytes (2^8)
- Offset range = 0–255

- Page table entries = 256 (one per page)
- TLB entries = 16 (cache for page → frame mapping)

- Physical memory:
    - 256 frames
    - Each frame = 256 bytes
    - Total = 65,536 bytes

- IMPORTANT:
    Physical memory = Virtual memory size
    → NO page replacement needed

- Backing store:
    - Contains all pages
    - Each page = 256 bytes
    - Read from disk only on page fault

- Translation order:
    1. Check TLB
    2. If miss → check page table
    3. If not in memory → PAGE FAULT → load from backing store
    4. Compute physical address = frame * 256 + offset

- TLB replacement policy:
    FIFO (First-In-First-Out)
*/

#define PAGE_SIZE 256          // Size of each page (bytes)
#define PAGE_TABLE_SIZE 256    // Number of pages
#define TLB_SIZE 16            // Number of entries in TLB
#define FRAME_SIZE 256         // Size of each frame (same as page)
#define NUM_FRAMES 256         // Total number of frames in memory

// TLB ENTRY STRUCTURE
typedef struct {
    int page;
    int frame;
} TLBEntry;
// SEARCH TLB (returns frame or -1 if not found)
int search_tlb(TLBEntry tlb[], int page) {
    for (int i = 0; i < TLB_SIZE; i++) {
        if (tlb[i].page == page) {
            return tlb[i].frame;
        }
    }
    return -1;
}
// ADD ENTRY TO TLB (FIFO replacement)
void add_to_tlb(TLBEntry tlb[], int page, int frame, int *tlb_index) {
    tlb[*tlb_index].page = page;
    tlb[*tlb_index].frame = frame;
    *tlb_index = (*tlb_index + 1) % TLB_SIZE;
}

int main(int argc, char *argv[]) {

    // CHECK INPUT ARGUMENT
    if (argc != 2) {
        fprintf(stderr, "Usage: %s addresses.txt\n", argv[0]);
        return 1;
    }

    // OPEN FILES
    FILE *address_file = fopen(argv[1], "r");
    FILE *backing_store = fopen("BACKING_STORE.bin", "rb");

    if (!address_file || !backing_store) {
        perror("File error");
        return 1;
    }

    // INITIALIZE PAGE TABLE (all invalid = -1)
    int page_table[PAGE_TABLE_SIZE];
    for (int i = 0; i < PAGE_TABLE_SIZE; i++) {
        page_table[i] = -1;
    }

    // INITIALIZE TLB (empty)
    TLBEntry tlb[TLB_SIZE];
    for (int i = 0; i < TLB_SIZE; i++) {
        tlb[i].page = -1;
        tlb[i].frame = -1;
    }

    // PHYSICAL MEMORY
    signed char physical_memory[NUM_FRAMES][FRAME_SIZE];

    // TRACKING VARIABLES
    int next_free_frame = 0;
    int tlb_index = 0;
    int total_addresses = 0;
    int page_faults = 0;
    int tlb_hits = 0;

    int logical_address;

    // MAIN LOOP: READ EACH LOGICAL ADDRESS
    while (fscanf(address_file, "%d", &logical_address) == 1) {

        total_addresses++;


        // SPLIT LOGICAL ADDRESS → PAGE + OFFSET

        int masked = logical_address & 0xFFFF;
        int page = (masked >> 8) & 0xFF;
        int offset = masked & 0xFF;


        // STEP 1: CHECK TLB

        int frame = search_tlb(tlb, page);

        if (frame != -1) {
            // TLB HIT
            tlb_hits++;
        } else {

    
            // STEP 2: CHECK PAGE TABLE
    
            frame = page_table[page];

            if (frame == -1) {

        
                // PAGE FAULT → LOAD FROM BACKING STORE
        
                page_faults++;

                frame = next_free_frame++;
                
                // Move to correct position in backing store
                fseek(backing_store, page * PAGE_SIZE, SEEK_SET);

                // Read 256 bytes into physical memory
                fread(physical_memory[frame], sizeof(signed char), PAGE_SIZE, backing_store);

        
                // UPDATE PAGE TABLE
        
                page_table[page] = frame;
            }

    
            // UPDATE TLB (FIFO)
    
            add_to_tlb(tlb, page, frame, &tlb_index);
        }


        // COMPUTE PHYSICAL ADDRESS

        int physical_address = frame * FRAME_SIZE + offset;


        // GET VALUE FROM MEMORY

        signed char value = physical_memory[frame][offset];


        // PRINT RESULT (MATCHES correct.txt FORMAT)

        printf("Virtual address: %d Physical address: %d Value: %d\n",
               logical_address, physical_address, value);
    }

    // PRINT STATISTICS
    printf("Number of Translated Addresses = %d\n", total_addresses);
    printf("Page Faults = %d\n", page_faults);
    printf("Page Fault Rate = %.3f\n", (double)page_faults / total_addresses);
    printf("TLB Hits = %d\n", tlb_hits);
    printf("TLB Hit Rate = %.3f\n", (double)tlb_hits / total_addresses);

    // CLOSE FILES
    fclose(address_file);
    fclose(backing_store);

    return 0;
}