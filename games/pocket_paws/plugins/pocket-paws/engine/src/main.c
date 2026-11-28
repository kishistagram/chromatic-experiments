#include "core.h"

extern void paws_run(void) BANKED;

void core_reset_hook(void) {
    core_reset();
}

void main(void) {
    paws_run();
}
