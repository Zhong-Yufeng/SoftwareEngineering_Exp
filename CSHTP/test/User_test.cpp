#include"test.h"

void RunTests()
{
    RunCoreTests();
    RunStoreTests();
    RunServiceTests();
    RunDbTests();
    RunConcurrencyTests();
}
