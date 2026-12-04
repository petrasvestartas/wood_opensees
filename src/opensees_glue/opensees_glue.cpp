// opensees_glue.cpp
//
// OpenSees is normally used through an interpreter (Tcl or Python). Many
// OpenSees classes contain a small "OPS_Xxx()" factory function that reads
// arguments from that interpreter. We never call those factories: we build
// models directly in C++. But the linker still needs the interpreter
// functions to exist, so this file provides them.
//
// Every stub prints an error and returns a failure code, so if some code path
// ever does try to read interpreter input you will see it immediately instead
// of getting silent garbage.
//
// This file also defines the global error stream `opserr` that every OpenSees
// class writes its warnings to.

#include <OPS_Globals.h>
#include <StandardStream.h>
#include <elementAPI.h>

// ---------------------------------------------------------------------------
// Global output streams and globals that the interpreter normally defines.
// ---------------------------------------------------------------------------
static StandardStream sserr;
OPS_Stream *opserrPtr = &sserr;

// ---------------------------------------------------------------------------
// Interpreter input functions: not available in a pure C++ program.
// ---------------------------------------------------------------------------
namespace {
int no_interpreter(const char *fn)
{
    opserr << "wood_opensees: " << fn
           << " was called, but there is no Tcl/Python interpreter. "
              "Build objects directly in C++ instead.\n";
    return -1;
}
} // namespace

extern "C" int OPS_GetNDM() { return no_interpreter("OPS_GetNDM"), 0; }
extern "C" int OPS_GetNDF() { return no_interpreter("OPS_GetNDF"), 0; }
extern "C" int OPS_GetNumRemainingInputArgs() { return 0; }
extern "C" int OPS_ResetCurrentInputArg(int) { return 0; }
extern "C" int OPS_GetIntInput(int *, int *) { return no_interpreter("OPS_GetIntInput"); }
extern "C" int OPS_GetDoubleInput(int *, double *) { return no_interpreter("OPS_GetDoubleInput"); }
extern "C" const char *OPS_GetString()
{
    no_interpreter("OPS_GetString");
    return "";
}
Domain *OPS_GetDomain(void)
{
    no_interpreter("OPS_GetDomain");
    return nullptr;
}

// Interpreter output functions (used by e.g. material "getResponse" helpers).
extern "C" int OPS_SetIntOutput(int *, int *, bool) { return no_interpreter("OPS_SetIntOutput"); }
extern "C" int OPS_SetDoubleOutput(int *, double *, bool) { return no_interpreter("OPS_SetDoubleOutput"); }
extern "C" int OPS_SetString(const char *) { return no_interpreter("OPS_SetString"); }
extern "C" int OPS_SetStringList(std::vector<const char *> &) { return no_interpreter("OPS_SetStringList"); }
