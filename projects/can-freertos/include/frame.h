#ifndef LAB_FRAME_H
#define LAB_FRAME_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t id;
    uint8_t length;
    uint8_t data[8];
} LabFrame;

bool frame_example(unsigned index, LabFrame *result);
bool frame_equal(const LabFrame *left, const LabFrame *right);
uint32_t pack_word(const uint8_t bytes[4]);
void unpack_word(uint32_t word, uint8_t bytes[4]);
#endif
