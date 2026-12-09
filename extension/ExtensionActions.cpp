#include "Extension.hpp"

int16 FUSION_API Extension::Actions::WriteToVS(RunData* rdPtr, long param1, long param2)
{
	return 0; // Does nothing on Windows, use the built-in "write to debugger" action instead
}

int16 FUSION_API Extension::Actions::TriggerBreakpoint(RunData* rdPtr, long param1, long param2)
{
	return 1; // I could probably code something for this on Windows, but I'll leave it blank for the time being
}
