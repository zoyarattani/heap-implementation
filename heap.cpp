#include <iostream>
using namespace std;

// total fake memory size
const int HEAP_SIZE = 1000;

// each memory block has 6 header fields
const int HEADER_SIZE = 6;

// number of size-based free lists
const int NUM_LISTS = 20;

// positions inside each block header
const int SIZE = 0;        // total size of this block
const int USED = 1;        // 1 = used, 0 = free
const int PREV_BLOCK = 2;  // previous physical block in heap
const int NEXT_BLOCK = 3;  // next physical block in heap
const int PREV_FREE = 4;   // previous block in free list
const int NEXT_FREE = 5;   // next block in free list

// this array represents the whole heap
int heap[HEAP_SIZE];

// each freeList bucket stores free blocks of similar sizes
int freeList[NUM_LISTS];


// decides which free list a block belongs in
int get_bucket(int size) {
    int bucket = size / 50;

    if (bucket >= NUM_LISTS) {
        bucket = NUM_LISTS - 1;
    }

    return bucket;
}


// removes a free chunk from its doubly linked free list
void remove_free_chunk(int block) {
    int bucket = get_bucket(heap[block + SIZE]);

    int prev = heap[block + PREV_FREE];
    int next = heap[block + NEXT_FREE];

    if (prev != -1) {
        heap[prev + NEXT_FREE] = next;
    }
    else {
        freeList[bucket] = next;
    }

    if (next != -1) {
        heap[next + PREV_FREE] = prev;
    }

    heap[block + PREV_FREE] = -1;
    heap[block + NEXT_FREE] = -1;
}


// adds a free chunk into the correct free list
void add_free_chunk(int block) {
    int bucket = get_bucket(heap[block + SIZE]);

    heap[block + USED] = 0;
    heap[block + PREV_FREE] = -1;
    heap[block + NEXT_FREE] = freeList[bucket];

    if (freeList[bucket] != -1) {
        heap[freeList[bucket] + PREV_FREE] = block;
    }

    freeList[bucket] = block;
}


// initializes the heap
void init() {
    int i = 0;

    // empty every free list first
    while (i < NUM_LISTS) {
        freeList[i] = -1;
        i++;
    }

    // start with one giant free block
    heap[0 + SIZE] = HEAP_SIZE;
    heap[0 + USED] = 0;
    heap[0 + PREV_BLOCK] = -1;
    heap[0 + NEXT_BLOCK] = -1;
    heap[0 + PREV_FREE] = -1;
    heap[0 + NEXT_FREE] = -1;

    // put the big block into the free list
    add_free_chunk(0);
}


// allocates memory from the heap
int newvec(int requestedSize) {
    int totalSize = requestedSize + HEADER_SIZE;
    int bucket = get_bucket(totalSize);

    // search through free lists until a large enough block is found
    while (bucket < NUM_LISTS) {
        int block = freeList[bucket];

        while (block != -1) {
            if (heap[block + SIZE] >= totalSize) {
                remove_free_chunk(block);

                int oldSize = heap[block + SIZE];
                int remainingSize = oldSize - totalSize;

                // if the free block is bigger than needed, split it
                if (remainingSize >= HEADER_SIZE + 1) {
                    int newBlock = block + totalSize;

                    heap[newBlock + SIZE] = remainingSize;
                    heap[newBlock + USED] = 0;
                    heap[newBlock + PREV_BLOCK] = block;
                    heap[newBlock + NEXT_BLOCK] = heap[block + NEXT_BLOCK];
                    heap[newBlock + PREV_FREE] = -1;
                    heap[newBlock + NEXT_FREE] = -1;

                    if (heap[block + NEXT_BLOCK] != -1) {
                        heap[heap[block + NEXT_BLOCK] + PREV_BLOCK] = newBlock;
                    }

                    heap[block + SIZE] = totalSize;
                    heap[block + NEXT_BLOCK] = newBlock;

                    add_free_chunk(newBlock);
                }

                // mark the allocated block as used
                heap[block + USED] = 1;
                heap[block + PREV_FREE] = -1;
                heap[block + NEXT_FREE] = -1;

                // return the index where user data starts
                return block + HEADER_SIZE;
            }

            block = heap[block + NEXT_FREE];
        }

        bucket++;
    }

    // return -1 if there is no space
    return -1;
}


// frees memory and merges nearby free blocks
void freevec(int p) {
    if (p == -1) {
        return;
    }

    int block = p - HEADER_SIZE;

    heap[block + USED] = 0;

    int prev = heap[block + PREV_BLOCK];
    int next = heap[block + NEXT_BLOCK];

    // merge with previous block if it is free
    if (prev != -1 && heap[prev + USED] == 0) {
        remove_free_chunk(prev);

        heap[prev + SIZE] = heap[prev + SIZE] + heap[block + SIZE];
        heap[prev + NEXT_BLOCK] = heap[block + NEXT_BLOCK];

        if (heap[block + NEXT_BLOCK] != -1) {
            heap[heap[block + NEXT_BLOCK] + PREV_BLOCK] = prev;
        }

        block = prev;
    }

    // merge with next block if it is free
    next = heap[block + NEXT_BLOCK];

    if (next != -1 && heap[next + USED] == 0) {
        remove_free_chunk(next);

        heap[block + SIZE] = heap[block + SIZE] + heap[next + SIZE];
        heap[block + NEXT_BLOCK] = heap[next + NEXT_BLOCK];

        if (heap[next + NEXT_BLOCK] != -1) {
            heap[heap[next + NEXT_BLOCK] + PREV_BLOCK] = block;
        }
    }

    // add the final merged block back to free list
    add_free_chunk(block);
}


// prints all physical heap blocks
void print_heap() {
    int block = 0;

    cout << "\nCurrent heap:\n";

    while (block != -1) {
        cout << "[index " << block
            << ", size " << heap[block + SIZE];

        if (heap[block + USED] == 1) {
            cout << ", used]";
        }
        else {
            cout << ", free]";
        }

        cout << endl;

        block = heap[block + NEXT_BLOCK];
    }
}


// prints all free lists
void print_free_lists() {
    int i = 0;

    cout << "\nFree lists:\n";

    while (i < NUM_LISTS) {
        cout << "List " << i << ": ";

        int block = freeList[i];

        while (block != -1) {
            cout << block << "(size " << heap[block + SIZE] << ") ";
            block = heap[block + NEXT_FREE];
        }

        cout << endl;
        i++;
    }
}


// demo with random-sized allocations and frees
void random_size_demo() {
    cout << "\nRandom-sized allocation demo\n";

    int a = newvec(20);
    int b = newvec(75);
    int c = newvec(13);
    int d = newvec(100);

    print_heap();

    freevec(b);
    freevec(d);

    print_heap();

    int e = newvec(50);
    int f = newvec(10);

    print_heap();

    freevec(a);
    freevec(c);
    freevec(e);
    freevec(f);

    print_heap();
}


// demo with same-sized allocations and frees
void same_size_demo() {
    cout << "\nSame-sized allocation demo\n";

    int p1 = newvec(25);
    int p2 = newvec(25);
    int p3 = newvec(25);
    int p4 = newvec(25);
    int p5 = newvec(25);

    print_heap();

    freevec(p1);
    freevec(p2);
    freevec(p3);
    freevec(p4);
    freevec(p5);

    print_heap();
}


// demo based on assignment 3 heap usage
void assignment3_style_demo() {
    cout << "\nAssignment 3-style heap usage demo\n";

    // assignment 3 used newvec for I/O objects, buffers, and small arrays
    int ioObject = newvec(17);
    int buffer = newvec(128);
    int info = newvec(2);

    print_heap();

    freevec(info);
    freevec(buffer);
    freevec(ioObject);

    print_heap();
}


int main() {
    init();

    cout << "Initial heap:\n";
    print_heap();
    print_free_lists();

    random_size_demo();
    same_size_demo();
    assignment3_style_demo();

    print_free_lists();

    return 0;
}
