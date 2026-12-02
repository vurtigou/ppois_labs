#include <cstddef>
#include <cstdlib>
#include <new>

namespace {

int allocationsBeforeFailure = -1;

}

namespace lab3test {

void failAllocationAfter(int successfulAllocations) noexcept
{
    allocationsBeforeFailure = successfulAllocations;
}

} // namespace lab3test

void* operator new(std::size_t bytes)
{
    if (allocationsBeforeFailure == 0) {
        allocationsBeforeFailure = -1;
        throw std::bad_alloc();
    }
    if (allocationsBeforeFailure > 0) {
        --allocationsBeforeFailure;
    }
    if (auto* memory = std::malloc(bytes == 0 ? 1 : bytes)) {
        return memory;
    }
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
