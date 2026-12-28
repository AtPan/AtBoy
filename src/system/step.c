#include "atboy/opcode.h"
#include "atboy/system.h"

void atboy_step(struct atboy_system *atboy) {
    if (atboy->halt || atboy->stop)
        return;
    atboy_read_opcode(atboy);
    atboy_execute_opcode(atboy);
}
