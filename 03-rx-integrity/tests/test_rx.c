#include "classify_rx.h"
#undef NDEBUG
#include <assert.h>

int main(void)
{
    Observation rows[] = {
        {"alpha", "good", "good", "same", "same", "none"},
        {"beta", "good", "bad", "same", "same", "recovered"},
        {"gamma", "good", "good", "same", "different", "failed"},
        {"delta", "good", "", "same", "same", "none"},
        {"epsilon", "none", "good", "same", "same", "none"}
    };
    const unsigned expected[] = {0, MISMATCH, LATER_CHANGED | RETRY_FAILED,
                                 NO_RECHECK, NO_NIC};
    for (size_t i = 0; i < 5; ++i)
        assert(classify_rx(rows + i, 1, NULL) == expected[i]);
    rows[1].retry = "none";
    rows[2] = rows[0];
    assert(classify_rx(rows + 1, 2, NULL) == MISMATCH);
    rows[3].copy_to_later = "different";
    assert(classify_rx(rows + 3, 1, NULL) == (NO_RECHECK | LATER_CHANGED));

    Observation row = rows[0];
    row.sample = NULL;
    assert(!classify_rx(&row, 1, NULL));
    row.nic = row.recheck = "bad";
    assert(classify_rx(&row, 1, NULL) == BOTH_BAD);
    row.original_to_copy = "different";
    row.recheck = "good";
    assert(classify_rx(&row, 1, NULL) == (MISMATCH | COPY_CHANGED));
    row = (Observation){"unknown", NULL, "?", "", "unknown", NULL};
    assert(classify_rx(&row, 1, NULL) ==
           (NO_NIC | NO_RECHECK | COPY_UNKNOWN | LATER_UNKNOWN | RETRY_UNKNOWN));
    assert(classify_rx(NULL, 0, NULL) == EMPTY);
    puts("RX tests passed");
    return 0;
}
