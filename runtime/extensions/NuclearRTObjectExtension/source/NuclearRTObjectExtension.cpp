#include "NuclearRTObjectExtension.h"
#include "Application.h"
#include "Frame.h"
#include "InputBackend.h"

bool NuclearRTObjectExtension::IsDebugBuild()
{
#ifdef _DEBUG
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOnWindows()
{
#ifdef PLATFORM_WINDOWS
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOnMac()
{
#ifdef PLATFORM_MACOS
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOnLinux()
{
#ifdef PLATFORM_LINUX
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOnWeb()
{
#ifdef PLATFORM_WEB
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOniOS()
{
#ifdef PLATFORM_IOS
	return true;
#else
	return false;
#endif
}

bool NuclearRTObjectExtension::IsRunningOnSwitch()
{
#ifdef PLATFORM_SWITCH
	return true;
#else
	return false;
#endif
}