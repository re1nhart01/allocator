//
// Created by eugene on 12/4/26.
//

#pragma once


#include "allocator.h"

typedef struct {
    page_t* head;
    size_t capacity;
    size_t used;
} pbuffer_t;




pbuffer_t palloc(size_t capacity);
uint8_t pappend(pbuffer_t* buf, const void* src, size_t len);
uint8_t pread(const pbuffer_t* buf, size_t offset, void* dst, size_t len);
void pclear(pbuffer_t* buf);
uint8_t pfree(pbuffer_t* buf);

size_t pused(pbuffer_t* buf);
size_t pcap(pbuffer_t* buf);
page_t* phead(pbuffer_t* buf);
page_t* ptail(pbuffer_t* buf);
