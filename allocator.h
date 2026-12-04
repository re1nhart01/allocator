//
// Created by eugene on 12/4/26.
//

#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr size_t PAGE_SIZE      = 2048;
constexpr size_t PAGE_DATA_SIZE = PAGE_SIZE - sizeof(void *);

enum Status {
    STATUS_OK,
    STATUS_ERROR,
};

typedef struct heap {
    bool enabled;
    size_t heap_size;
} heap_t;

typedef struct page_s {
    struct page_s *next;
    uint8_t data[PAGE_DATA_SIZE];
} page_t;


void alloc_init(void);
page_t* alloc(size_t s);
uint8_t afree(page_t* page);
page_t* arealloc(page_t* page, size_t ns);


size_t get_free_pages();

uint8_t awrite(page_t* head, size_t offset, const void* src, size_t len);
uint8_t aread(const page_t* head, size_t offset, void* dst, size_t len);
