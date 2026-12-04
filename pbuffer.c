//
// Created by eugene on 12/4/26.
//

#include "pbuffer.h"

#include <stdlib.h>


pbuffer_t palloc(size_t capacity) {

    pbuffer_t buf = { .head = nullptr, .capacity = 0, .used = 0 };
    if (capacity == 0) {
        return buf;
    }

    page_t* mem = alloc(capacity);
    if (mem == nullptr) {
        return buf;
    }

    const size_t total_pages = (capacity + PAGE_DATA_SIZE - 1) / PAGE_DATA_SIZE;

    buf.head = mem;
    buf.capacity = total_pages * PAGE_DATA_SIZE;

    return buf;
}


uint8_t pappend(pbuffer_t* buf, const void* src, size_t len) {
    if (buf == nullptr || buf->head == nullptr || src == nullptr) {
        return STATUS_ERROR;
    }
    if (len == 0) return STATUS_OK;

    if (buf->used + len > buf->capacity) {
        const size_t missing = (buf->used + len) - buf->capacity;
        const size_t extra_pages = (missing + PAGE_DATA_SIZE - 1) / PAGE_DATA_SIZE;

        if (arealloc(buf->head, len) == nullptr) {
            return STATUS_ERROR;
        }

        buf->capacity += extra_pages * PAGE_DATA_SIZE;
    }


    if (awrite(buf->head, buf->used, src, len) != STATUS_OK) {
        return STATUS_ERROR;
    }

    buf->used += len;

    return STATUS_OK;
}


uint8_t pread(const pbuffer_t* buf, size_t offset, void* dst, size_t len) {
    if (buf == nullptr || buf->head == nullptr || dst == nullptr) {
        return STATUS_ERROR;
    }

    return aread(buf->head, offset, dst, len);
}


void pclear(pbuffer_t* buf) {
    if (buf != nullptr) {
        buf->used = 0;
    }
}


uint8_t pfree(pbuffer_t* buf) {
    if (buf == nullptr || buf->head == nullptr) {
        return STATUS_ERROR;
    }
    uint8_t ret = afree(buf->head);
    buf->head = nullptr;
    buf->capacity = 0;
    buf->used = 0;

    return ret;
}

size_t pused(pbuffer_t* buf) {
    if (buf == nullptr) {
        return 0;
    }
    return buf->used;
}

size_t pcap(pbuffer_t* buf) {
    if (buf == nullptr) {
        return 0;
    }
    return buf->capacity;
}

page_t* phead(pbuffer_t* buf) {
    if (buf == nullptr) {
        return nullptr;
    }
    return buf->head;
}

page_t* ptail(pbuffer_t* buf) {
    if (buf == nullptr) {
        return nullptr;
    }

    page_t* tail = buf->head;
    if (tail == nullptr) {
        return nullptr;
    }

    while (tail != nullptr) {
        tail = tail->next;
    }

    return tail;
}

