#include "frame.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    LabFrame sent;
    assert(!frame_example(0, &sent));
    for (unsigned n = 1; n <= 3; ++n) {
        assert(frame_example(n, &sent));
        uint32_t low = pack_word(sent.data);
        uint32_t high = pack_word(sent.data + 4);
        assert(low == 0x64636261u);
        assert(high == (0x00676665u | ((uint32_t)('0' + n) << 24)));
        LabFrame readback = {.id = (uint16_t)n, .length = 8};
        unpack_word(low, readback.data);
        unpack_word(high, readback.data + 4);
        assert(frame_equal(&sent, &readback));
        readback.data[7] = 0;
        assert(!frame_equal(&sent, &readback));
    }
    assert(!frame_example(4, &sent));
    puts("PASS 3 frame vectors and mismatch checks");
    return 0;
}
