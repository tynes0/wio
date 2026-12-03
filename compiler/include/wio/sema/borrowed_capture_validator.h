#pragma once

namespace wio
{
    struct Program;
}

namespace wio::sema
{
    // Source-level, intraprocedural escape checks. Consumes semantic identities;
    // never extends an owner's lifetime or rewrites capture ownership.
    void validateBorrowedCaptureEscapes(Program& program);
} // namespace wio::sema
