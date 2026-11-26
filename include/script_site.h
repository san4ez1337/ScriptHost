#ifndef SCRIPT_SITE_H
#define SCRIPT_SITE_H

//#define COBJMACROS

#include <windows.h>
#include <ole2.h>
#include <activscp.h>

HRESULT ScriptSite_Create(IActiveScriptSite **ppSite);

#endif
