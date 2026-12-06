#include "Extension.hpp"

long FUSION_API Extension::Conditions::RunningOnNrt(RunData* rdPtr, long param1, long param2)
{
	return false; // Nrt = NuclearRT
}

long FUSION_API Extension::Conditions::RunningDebug(RunData* rdPtr, long param1, long param2)
{
	return false;
}
/*
long FUSION_API Extension::Conditions::RunningCompiled(RunData* rdPtr, long param1, long param2)
{
	return false;
}
*/
long FUSION_API Extension::Conditions::RunningOnNrtWin(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtMac(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtLnx(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtWeb(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtAnd(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtiOS(RunData* rdPtr, long param1, long param2)
{
	return false;
}

long FUSION_API Extension::Conditions::RunningOnNrtSwt(RunData* rdPtr, long param1, long param2)
{
	return false;
}