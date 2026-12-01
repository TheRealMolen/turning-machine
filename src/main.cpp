#include "pch.h"

#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest.h"

#include "libmolen.h"
#include "tape.h"

// -------------------------------------------------------------------
// -------------------------------------------------------------------

void guarded_main([[maybe_unused]] int argc, [[maybe_unused]] const char** argv)
{
    cout << "turning machine, v0.0.1" << endl;
}

// -------------------------------------------------------------------

pair<bool,int> run_unit_tests(int& argc, const char**& argv)
{
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);

    int result = ctx.run();

    return { ctx.shouldExit(), result };
}

// -------------------------------------------------------------------

int main(int argc, const char** argv)
{
    const auto& [shouldExit,testResult] = run_unit_tests(argc, argv);
    if (shouldExit)
        return testResult;

    try {
        guarded_main(argc, argv);
    }
    catch (const string msg)
    {
        cerr << "\n\nCatastrophe: " << msg << endl;
        return 1000;
    }

    return testResult;
}

// -------------------------------------------------------------------


