# Page-Based Custom Memory Allocator

A lightweight, deterministic page-chain memory allocator written in **C23**, designed for **STM32F4** microcontrollers (ARM Cortex-M4 without an MMU) and other resource-constrained embedded systems.

This allocator completely eliminates external memory fragmentation by partitioning a static SRAM pool into fixed **2048-byte pages** and dynamically linking them into singly-linked chains for arbitrary-sized allocations.

---

## Features & Architecture

* **Zero External Fragmentation:** The static heap region is divided into fixed-size pages (`PAGE_SIZE = 2048` bytes). Any free page can satisfy any allocation request.
* **Chained Allocations:** Requests exceeding a single page's payload capacity (`> 2044` bytes) are seamlessly fulfilled by linking multiple pages via an intrusive `next` pointer.
* **Virtual Contiguous I/O:** The `awrite` and `aread` functions abstract away page boundaries, allowing callers to read and write data at arbitrary byte offsets (`offset`) as if the memory were contiguous.
* **Memory Safety & Validation:** `afree` validates every node in the chain against heap boundaries and page alignment (`% PAGE_SIZE`) before zeroing out payload data and returning pages to the free pool.
* **Modern C23 Standard:** Built using `nullptr`, `constexpr`, and `alignas`, with zero dependency on standard `malloc`/`free`.

### Page Layout (`page_t`)

Each page occupies exactly `2048` bytes (`2 KB`):

```text
+-----------------------+-----------------------------------------------+
|   next (4 bytes)      |             data (2044 bytes)                 |
|  pointer to the next  |               usable payload                  |
|   page in the chain   |                                               |
+-----------------------+-----------------------------------------------+
0                       4                                            2048
```

---

## Getting Started

### 1. CMake Integration

The library requires `HEAP_SIZE` (in bytes) to be defined at compile time:

```cmake
add_subdirectory(allocator)

target_link_libraries(your_target PRIVATE allocator)
target_compile_definitions(allocator PUBLIC HEAP_SIZE=98304) # 96 KB (48 pages)
```

### 2. Usage Example

```c
#include "allocator.h"
#include <stdint.h>

typedef struct {
    uint32_t id;
    float temperature;
    uint8_t payload[64];
} sensor_packet_t;

int main(void) {
    // 1. Initialize the page pool
    alloc_init();

    // 2. Allocate memory (e.g., 5000 bytes -> allocates a chain of 3 pages)
    page_t* buffer = alloc(5000);
    if (buffer == nullptr) {
        // Out of memory
        while (1);
    }

    // 3. Write a struct at an arbitrary offset (even across page boundaries)
    sensor_packet_t tx_pkt = {
        .id = 42,
        .temperature = 24.5f,
        .payload = {1, 2, 3, 4}
    };

    size_t offset = 2030; // Spans across the boundary of page 1 and page 2 (2044 bytes)
    if (awrite(buffer, offset, &tx_pkt, sizeof(tx_pkt)) != STATUS_OK) {
        // Write out-of-bounds error
    }

    // 4. Read the data back into a properly aligned local struct
    sensor_packet_t rx_pkt = {0};
    if (aread(buffer, offset, &rx_pkt, sizeof(rx_pkt)) == STATUS_OK) {
        // Data successfully retrieved
    }

    // 5. Free the entire page chain back to the pool
    afree(buffer);
    buffer = nullptr;

    return 0;
}
```

---

## API Reference

| Function | Description |
| :--- | :--- |
| `void alloc_init(void)` | Initializes the static `heap_sram` buffer and links all pages into the `free_list`. Must be called once at startup. |
| `page_t* alloc(size_t s)` | Allocates a chain of pages large enough to hold `s` bytes. Returns a pointer to the head page, or `nullptr` if `s == 0` or insufficient free pages remain. |
| `uint8_t afree(page_t* page)` | Validates all pages in the chain, wipes their payload with zeros, and returns them to `free_list`. Returns `STATUS_OK` or `STATUS_ERROR`. |
| `uint8_t awrite(page_t* head, size_t offset, const void* src, size_t len)` | Copies `len` bytes from `src` into the page chain starting at byte `offset`. Handles cross-page splits automatically. |
| `uint8_t aread(const page_t* head, size_t offset, void* dst, size_t len)` | Copies `len` bytes from the page chain starting at byte `offset` into `dst`. |
| `size_t get_free_pages(void)` | Returns the current number of available pages in the pool. |

---

## Thread & Interrupt Safety

This allocator is designed to be minimal and lock-free for single-threaded execution. If `alloc()` or `afree()` are called concurrently from Interrupt Service Routines (ISRs) or multiple RTOS tasks (e.g., FreeRTOS), wrap the calls or internal `free_list` manipulations in a critical section (`__disable_irq()` / `__enable_irq()` or `taskENTER_CRITICAL()`).

---

## License

MIT License — feel free to use and adapt for your embedded projects.