#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ll long long
#define ROWS 1080
#define COLS 1920
#define PAGE_SIZE 4096
#define MAX_PT_SIZE 5000

int k, f;

typedef struct{
    unsigned char R, G, B;
} pixel;

//Doubly Linked List Implementation
typedef struct node{
  int page;
  struct node *prev, *next;
} node;

node *PT[MAX_PT_SIZE];
node *front, *last;
ll nPageFaults;
ll nTotalAccesses;
int nLoaded;

void init(){
    memset(PT, 0, sizeof(PT));
    front = last = NULL;
    nLoaded = 0;
    nPageFaults = 0;
    nTotalAccesses = 0;

}

void page_access(int page){
    nTotalAccesses++;
    //the page already exists in the memory
    if(PT[page] != NULL){
        node * ptr_page = PT[page];
        if(ptr_page == front){
            //do nothing
            ;
        }
        //else if I need to do alot
        else{
            //Put the page at the front
            //Step 1: Remove the node from the list
            if(ptr_page == last){
                last = ptr_page -> prev;
                last -> next = NULL;
            }
            else{
                ptr_page -> prev -> next = ptr_page -> next;
                ptr_page -> next -> prev = ptr_page -> prev;
            }
            //Step 2: Add the node to the front
            ptr_page -> next = front;
            ptr_page -> prev =  NULL;
            front -> prev = ptr_page;
            //Step 3: Update the ptr at the end
            front = ptr_page;
        }
    }
    //add the page to the memory
    else{
        nPageFaults++;
        //Create a node
        node *new_node;
        //Just add one node in the starting
        if(nLoaded < f){
            new_node = (node *)malloc(sizeof(node));
            new_node -> page = page;
            nLoaded++;
            //If list is not created till now
            if(front == NULL){
               new_node -> next = new_node -> prev = NULL;
               front = last = new_node;
            }
            //List is already created
            else{
               new_node -> next = front;
               new_node -> prev = NULL;
               front -> prev = new_node;
               front = new_node;
            }
            PT[page] = new_node;
        }
        //Remove the last node and add the starting node in the front
        else{
            // Remove the last node and reuse it for the new page
            PT[last -> page] = NULL;
            new_node = last;
            if (last -> prev != NULL) {
                // Shift the last pointer one position back
                last = last -> prev;
                last -> next = NULL;
            } else {
                // Only one node in the list
                front = last = NULL;
            }
            // Insert at front
            //configure the node
            new_node->page = page;
            new_node->prev = NULL;
            new_node->next = front;
            //configure the front : shift it to the front and make front = new_node 
            if (front != NULL) front -> prev = new_node;
            front = new_node;
            //configure the last : already configured upar just shift
            if (last == NULL) last = new_node;
            // update the Page Table
            PT[page] = new_node;
        }
    }
}

/*
 * Scheme 1: unsigned char R[1080][1920], G[1080][1920], B[1080][1920];
 *           unsigned char r[1080][1920], g[1080][1920], b[1080][1920];
 * R[i][j] is at offset i*1920 + j from R
*/

void schema1(){
   ll offset = (ll)ROWS * COLS * sizeof(unsigned char);
   ll R = 0;
   ll G = R + offset;
   ll B = G + offset;
   ll r = B + offset;
   ll g = r + offset;
   ll b = g + offset;
   
   for (int i = 0; i < ROWS; ++i) {
      for (int j = 0; j< COLS; ++j) {  
        int rowstart = i - k; if (rowstart < 0) rowstart = 0;
        int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
        int colstart = j - k; if (colstart < 0) colstart = 0;
        int colend = j + k; if (colend >= COLS) colend = COLS-1;
        for (int row = rowstart; row <= rowend; ++row) {
            for (int col = colstart; col <= colend; ++col) {
                if ((row - i) * (row - i) + (col - j) * (col - j) <= k * k) {
                    // Access R, G, B input pixels
                    /*
                    Finding the page number by diving the memory positon by page size
                    */
                    page_access((int)((R + ((ll)row*COLS + col) * sizeof(unsigned char)) / PAGE_SIZE));
                    page_access((int)((G + ((ll)row*COLS + col) * sizeof(unsigned char)) / PAGE_SIZE));
                    page_access((int)((B + ((ll)row*COLS + col) * sizeof(unsigned char)) / PAGE_SIZE));
                }
            }
        }
        // Output pixels
        page_access((int)((r + ((ll)i*COLS + j) * sizeof(unsigned char)) / PAGE_SIZE));
        page_access((int)((g + ((ll)i*COLS + j) * sizeof(unsigned char)) / PAGE_SIZE));
        page_access((int)((b + ((ll)i*COLS + j) * sizeof(unsigned char)) / PAGE_SIZE));
     }
   }
}

// Scheme 2: One static array of char
void schema2() {
    ll RGB = 0;
    ll rgb = RGB + (ll)ROWS * COLS * 3 * sizeof(unsigned char);
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= COLS) colend = COLS-1;
            for (int row = rowstart; row <= rowend; ++row) {
                for (int col = colstart; col <= colend; ++col) {
                    if ((row-i)*(row-i) + (col-j)*(col-j) <= k*k) {
                        page_access((int)((RGB + ((ll)row*COLS*3 + 3*col) * sizeof(unsigned char)) / PAGE_SIZE));
                        page_access((int)((RGB + ((ll)row*COLS*3 + 3*col + 1) * sizeof(unsigned char)) / PAGE_SIZE));
                        page_access((int)((RGB + ((ll)row*COLS*3 + 3*col + 2) * sizeof(unsigned char)) / PAGE_SIZE));
                    }
                }
            }
            page_access((int)((rgb + ((ll)i*COLS*3 + 3*j) * sizeof(unsigned char)) / PAGE_SIZE));
            page_access((int)((rgb + ((ll)i*COLS*3 + 3*j + 1) * sizeof(unsigned char)) / PAGE_SIZE));
            page_access((int)((rgb + ((ll)i*COLS*3 + 3*j + 2) * sizeof(unsigned char)) / PAGE_SIZE));
        }
    }
}

// Scheme 3: One static array of struct
void schema3() {
    ll RGB = 0;
    ll rgb = RGB + (ll)ROWS * COLS * 4;
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= COLS) colend = COLS-1;
            for (int row = rowstart; row <= rowend; ++row) {
                for (int col = colstart; col <= colend; ++col) {
                    if ((row-i)*(row-i) + (col-j)*(col-j) <= k*k) {
                        // We will assume that sizeof(pixel) = 4
                        page_access((int)((RGB + ((ll)row*COLS + col) * 4) / PAGE_SIZE));
                    }
                }
            }
            page_access((int)((rgb + ((ll)i*COLS + j) * 4) / PAGE_SIZE));
        }
    }
}

// Scheme 4: Three dynamic arrays
void schema4() {
    ll RP = 0;
    ll R  = RP + (ll)ROWS * 8;
    ll GP = R  + (ll)ROWS * COLS;
    ll G  = GP + (ll)ROWS * 8;
    ll BP = G  + (ll)ROWS * COLS;
    ll B  = BP + (ll)ROWS * 8;
    ll rp = B  + (ll)ROWS * COLS;
    ll r  = rp + (ll)ROWS * 8;
    ll gp = r  + (ll)ROWS * COLS;
    ll g  = gp + (ll)ROWS * 8;
    ll bp = g  + (ll)ROWS * COLS;
    ll b  = bp + (ll)ROWS * 8;
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= COLS) colend = COLS-1;
            for (int row = rowstart; row <= rowend; ++row) {
                for (int col = colstart; col <= colend; ++col) {
                    if ((row-i)*(row-i) + (col-j)*(col-j) <= k*k) {
                        page_access((int)((RP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((R  + (ll)row * COLS + col) / PAGE_SIZE));
                        page_access((int)((GP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((G  + (ll)row * COLS + col) / PAGE_SIZE));
                        page_access((int)((BP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((B  + (ll)row * COLS + col) / PAGE_SIZE));
                    }
                }
            }
            page_access((int)((rp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((r  + (ll)i * COLS + j) / PAGE_SIZE));
            page_access((int)((gp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((g  + (ll)i * COLS + j) / PAGE_SIZE));
            page_access((int)((bp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((b  + (ll)i * COLS + j) / PAGE_SIZE));
        }
    }
}

// Scheme 5: One dynamic array of char
void schema5() {
    ll RGBP = 0;
    ll RGB  = RGBP + (ll)ROWS * 8;
    ll rgbp = RGB  + (ll)ROWS * COLS * 3;
    ll rgb  = rgbp + (ll)ROWS * 8;
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= COLS) colend = COLS-1;
            for (int row = rowstart; row <= rowend; ++row) {
                for (int col = colstart; col <= colend; ++col) {
                    if ((row-i)*(row-i) + (col-j)*(col-j) <= k*k) {
                        page_access((int)((RGBP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((RGB  + (ll)row * COLS*3 + 3*col) / PAGE_SIZE));
                        page_access((int)((RGBP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((RGB  + (ll)row * COLS*3 + 3*col + 1) / PAGE_SIZE));
                        page_access((int)((RGBP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((RGB  + (ll)row * COLS*3 + 3*col + 2) / PAGE_SIZE));
                    }
                }
            }
            page_access((int)((rgbp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((rgb  + (ll)i * COLS*3 + 3*j) / PAGE_SIZE));
            page_access((int)((rgbp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((rgb  + (ll)i * COLS*3 + 3*j + 1) / PAGE_SIZE));
            page_access((int)((rgbp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((rgb  + (ll)i * COLS*3 + 3*j + 2) / PAGE_SIZE));
        }
    }
}

// Scheme 6: One dynamic array of struct
void schema6() {
    ll RGBP = 0;
    ll RGB  = RGBP + (ll)ROWS * 8;
    ll rgbp = RGB  + (ll)ROWS * COLS * 4;
    ll rgb  = rgbp + (ll)ROWS * 8;
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            int rowstart = i - k; if (rowstart < 0) rowstart = 0;
            int rowend = i + k; if (rowend >= ROWS) rowend = ROWS-1;
            int colstart = j - k; if (colstart < 0) colstart = 0;
            int colend = j + k; if (colend >= COLS) colend = COLS-1;
            for (int row = rowstart; row <= rowend; ++row) {
                for (int col = colstart; col <= colend; ++col) {
                    if ((row-i)*(row-i) + (col-j)*(col-j) <= k*k) {
                        page_access((int)((RGBP + (ll)row * 8) / PAGE_SIZE));
                        page_access((int)((RGB  + ((ll)row * COLS + col) * 4) / PAGE_SIZE));
                    }
                }
            }
            page_access((int)((rgbp + (ll)i * 8) / PAGE_SIZE));
            page_access((int)((rgb  + ((ll)i * COLS + j) * 4) / PAGE_SIZE));
        }
    }
}


void print_results(const char *label) {
    double fault_rate = 100.0 * nPageFaults / nTotalAccesses;
    double time_sec = (double)nPageFaults * 10e-3 + (double)(nTotalAccesses - nPageFaults) * 100e-9;
    printf("%s\n", label);
    printf("    Total number of memory accesses = %lld\n", nTotalAccesses);
    printf("    Total number of page faults = %lld\n", nPageFaults);
    printf("    Page fault rate (percentage) = %.2f\n", fault_rate);
    printf("    Total memory access time = %.2f sec\n", time_sec);
}

int main(int argc, char *argv[]){
    if(argc != 3){
        printf("Usage: %s <radius_of_blurring> <no_of_frames>\n", argv[0]);
        exit(1);
    }
    k = atoi(argv[1]);
    f = atoi(argv[2]);

    printf("+++ k = %d, f = %d\n", k, f);

    init(); schema1(); print_results("+++ Scheme 1: Three static arrays");
    init(); schema2(); print_results("+++ Scheme 2: One static array of char");
    init(); schema3(); print_results("+++ Scheme 3: One static array of struct");
    init(); schema4(); print_results("+++ Scheme 4: Three dynamic arrays");
    init(); schema5(); print_results("+++ Scheme 5: One dynamic array of char");
    init(); schema6(); print_results("+++ Scheme 6: One dynamic array of struct");

    return 0;
}