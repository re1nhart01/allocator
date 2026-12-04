//
// Created by eugene on 12/4/26.
//

#include "allocator.h"

#include <string.h>

#ifdef HEAP_SIZE
constexpr size_t PAGE_COUNT = HEAP_SIZE / PAGE_SIZE;

alignas(4) static uint8_t heap_sram[HEAP_SIZE];

static page_t *free_list = nullptr;
static size_t free_pages_count = 0;


void alloc_init(void) {
    page_t* page = (page_t*)heap_sram;
    page_t* head = page;

    for (size_t p = 0; p < PAGE_COUNT - 1; p++) {
        page->next = page + 1;
        page = page->next;
    }

    page->next = nullptr;
    free_list = head;
    free_pages_count = PAGE_COUNT;
}

page_t* alloc(size_t s) {
    if (s == 0) return nullptr;

    const size_t pages_needed = (s + PAGE_DATA_SIZE - 1) / PAGE_DATA_SIZE;

    if (pages_needed == 0) {
        return nullptr;
    }

    if (pages_needed > free_pages_count) {
        return nullptr;
    }

    page_t* head = free_list;
    page_t* tail = free_list;

    for (size_t p = 0; p < pages_needed - 1; p++) {
        tail = tail->next;
    }

    free_pages_count-= pages_needed;

    free_list = tail->next;

    tail->next = nullptr;

    return head;
}

page_t* arealloc(page_t* page, const size_t ns) {
    if (ns == 0) return page;

    page_t* new_head = alloc(ns);

    if (new_head == nullptr) {
        return nullptr;
    }

    if (page == nullptr) {
        return new_head;
    }

    page_t* curr = page;

    while (curr->next != nullptr) {
        curr = curr->next;
    }

    curr->next = new_head;

    return page;
}

uint8_t afree(page_t* page) {
    if (page == nullptr) {
        return STATUS_ERROR;
    }
    page_t* tail = page;

    const uintptr_t addr_start = (uintptr_t)heap_sram;
    const uintptr_t addr_end = addr_start + HEAP_SIZE;

    while (tail != nullptr) {
        const uintptr_t addr = (uintptr_t)tail;

        if (addr < addr_start || addr >= addr_end || ((addr - addr_start) % PAGE_SIZE) != 0) {
            return STATUS_ERROR;
        }

        memset(tail->data, 0,  PAGE_DATA_SIZE);
        page_t* next_page = tail->next;
        tail->next = free_list;
        free_list = tail;
        free_pages_count++;
        tail = next_page;
    }

    return STATUS_OK;
}

uint8_t awrite(page_t* head, size_t offset, const void* src, size_t len) {
    if (head == nullptr || src == nullptr) {
        return STATUS_ERROR;
    }

    if (len == 0) {
        return STATUS_OK;
    }

    const uint8_t* src_bytes = (const uint8_t*)src;
    page_t* curr = head;

    while (offset >= PAGE_DATA_SIZE) {
        if (curr->next == nullptr) {
            return STATUS_ERROR;
        }
        curr = curr->next;
        offset -= PAGE_DATA_SIZE;
    }

    size_t written = 0;

    while (written < len) {
        const size_t page_space = PAGE_DATA_SIZE - offset;
        const size_t remaining = len - written;
        const size_t chunk = remaining < page_space ? remaining : page_space;

        memcpy(curr->data + offset, src_bytes + written, chunk);

        written += chunk;
        offset = 0;

        if (written < len) {
            if (curr->next == nullptr) {
                return STATUS_ERROR;
            }
            curr = curr->next;
        }
    }

    return STATUS_OK;
}


uint8_t aread(const page_t* head, size_t offset, void* dst, size_t len) {
    if (head == nullptr || dst == nullptr) {
        return STATUS_ERROR;
    }

    if (len == 0) {
        return STATUS_OK;
    }

    uint8_t* dst_bytes = (uint8_t*)dst;
    const page_t* curr = head;

    while (offset >= PAGE_DATA_SIZE) {
        if (curr->next == nullptr) {
            return STATUS_ERROR;
        }
        curr = curr->next;
        offset -= PAGE_DATA_SIZE;
    }

    size_t written = 0;

    while (written < len) {
        const size_t page_space = PAGE_DATA_SIZE - offset;
        const size_t remaining = len - written;
        const size_t chunk = remaining < page_space ? remaining : page_space;

        memcpy(dst_bytes + written, curr->data + offset, chunk);

        written += chunk;
        offset = 0;

        if (written < len) {
            if (curr->next == nullptr) {
                return STATUS_ERROR;
            }
            curr = curr->next;
        }
    }

    return STATUS_OK;
}

size_t get_free_pages(void) {
    return free_pages_count;
}

#else
    #error "HEAP_SIZE is not defined. Define it via CMake target_compile_definitions."
#endif
