#include "frame.h"

bool frame_example(unsigned index, LabFrame *result)
{
    if (index < 1 || index > 3) { return false; }
    result->id = (uint16_t)index;
    result->length = 8;
    for (unsigned i = 0; i < 7; ++i) { result->data[i] = (uint8_t)('a' + i); }
    result->data[7] = (uint8_t)('0' + index);
    return true;
}

bool frame_equal(const LabFrame *left, const LabFrame *right)
{
    if (left->id != right->id || left->length != right->length || left->length > 8) {
        return false;
    }
    for (unsigned i = 0; i < left->length; ++i) {
        if (left->data[i] != right->data[i]) { return false; }
    }
    return true;
}

uint32_t pack_word(const uint8_t bytes[4])
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

void unpack_word(uint32_t word, uint8_t bytes[4])
{
    for (unsigned i = 0; i < 4; ++i) { bytes[i] = (uint8_t)(word >> (8u * i)); }
}
