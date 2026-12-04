#pragma once

enum class MoveFault
{
    none,
    interrupt_retire,
    interrupt_add,
    interrupt_commit,
    interrupt_link,
    occupy_destination,
    fail_source_unlink,
    fail_both_unlinks,
};

extern MoveFault move_fault;
