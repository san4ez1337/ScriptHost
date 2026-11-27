#ifndef SCRIPT_SITE_H
#define SCRIPT_SITE_H

#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <activscp.h>

/* Создаёт Script Site и передаёт ему COM-объект App. */
HRESULT ScriptSite_Create(
    IDispatch *app,
    IActiveScriptSite **ppSite
);

#endif