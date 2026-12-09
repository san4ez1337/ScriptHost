//#define COBJMACROS

#include <stdio.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <activscp.h>

#include "script_site.h"

typedef struct ScriptSite
{
    IActiveScriptSite iface;
    LONG refCount;
    IDispatch *app;
} ScriptSite;

/* Forward declarations */

static HRESULT STDMETHODCALLTYPE Site_QueryInterface(
    IActiveScriptSite *This,
    REFIID riid,
    void **ppvObject
);

static ULONG STDMETHODCALLTYPE Site_AddRef(
    IActiveScriptSite *This
);

static ULONG STDMETHODCALLTYPE Site_Release(
    IActiveScriptSite *This
);

static HRESULT STDMETHODCALLTYPE Site_GetLCID(
    IActiveScriptSite *This,
    LCID *plcid
);

static HRESULT STDMETHODCALLTYPE Site_GetItemInfo(
    IActiveScriptSite *This,
    LPCOLESTR pstrName,
    DWORD dwReturnMask,
    IUnknown **ppiunkItem,
    ITypeInfo **ppti
);

static HRESULT STDMETHODCALLTYPE Site_GetDocVersionString(
    IActiveScriptSite *This,
    BSTR *pbstrVersionString
);

static HRESULT STDMETHODCALLTYPE Site_OnScriptTerminate(
    IActiveScriptSite *This,
    const VARIANT *pvarResult,
    const EXCEPINFO *pexcepinfo
);

static HRESULT STDMETHODCALLTYPE Site_OnStateChange(
    IActiveScriptSite *This,
    SCRIPTSTATE ssScriptState
);

static HRESULT STDMETHODCALLTYPE Site_OnScriptError(
    IActiveScriptSite *This,
    IActiveScriptError *pScriptError
);

static HRESULT STDMETHODCALLTYPE Site_OnEnterScript(
    IActiveScriptSite *This
);

static HRESULT STDMETHODCALLTYPE Site_OnLeaveScript(
    IActiveScriptSite *This
);

/* IActiveScriptSite vtable */

static IActiveScriptSiteVtbl g_SiteVtbl =
{
    Site_QueryInterface,
    Site_AddRef,
    Site_Release,
    Site_GetLCID,
    Site_GetItemInfo,
    Site_GetDocVersionString,
    Site_OnScriptTerminate,
    Site_OnStateChange,
    Site_OnScriptError,
    Site_OnEnterScript,
    Site_OnLeaveScript
};

/* Convert interface pointer to our structure */

static ScriptSite *GetSite(
    IActiveScriptSite *This
)
{
    return (ScriptSite *)This;
}

/* IUnknown */

static HRESULT STDMETHODCALLTYPE Site_QueryInterface(
    IActiveScriptSite *This,
    REFIID riid,
    void **ppvObject
)
{
    if (ppvObject == NULL)
        return E_POINTER;

    *ppvObject = NULL;

    if (IsEqualIID(riid, &IID_IUnknown) ||
        IsEqualIID(riid, &IID_IActiveScriptSite))
    {
        *ppvObject = This;
        Site_AddRef(This);
        return S_OK;
    }

    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE Site_AddRef(
    IActiveScriptSite *This
)
{
    ScriptSite *site = GetSite(This);

    return (ULONG)InterlockedIncrement(&site->refCount);
}

static ULONG STDMETHODCALLTYPE Site_Release(
    IActiveScriptSite *This
)
{
    ScriptSite *site = GetSite(This);

    LONG count = InterlockedDecrement(&site->refCount);

    if (count == 0)
    {
        if (site->app != NULL)
        {
            site->app->lpVtbl->Release(site->app);
            site->app = NULL;
        }
    
        HeapFree(GetProcessHeap(), 0, site);
        return 0;
    }

    return (ULONG)count;
}

/* IActiveScriptSite */

static HRESULT STDMETHODCALLTYPE Site_GetLCID(
    IActiveScriptSite *This,
    LCID *plcid
)
{
    (void)This;

    if (plcid == NULL)
        return E_POINTER;

    *plcid = GetUserDefaultLCID();

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_GetItemInfo(
    IActiveScriptSite *This,
    LPCOLESTR pstrName,
    DWORD dwReturnMask,
    IUnknown **ppiunkItem,
    ITypeInfo **ppti
)
{
    ScriptSite *site = GetSite(This);

    if (pstrName == NULL)
        return E_INVALIDARG;

    if (ppiunkItem != NULL)
        *ppiunkItem = NULL;

    if (ppti != NULL)
        *ppti = NULL;

    if (_wcsicmp(pstrName, L"App") != 0)
        return TYPE_E_ELEMENTNOTFOUND;

    if ((dwReturnMask & SCRIPTINFO_IUNKNOWN) != 0)
    {
        if (ppiunkItem == NULL)
            return E_POINTER;

        if (site->app == NULL)
            return E_UNEXPECTED;

        /*
         * Передаём движку интерфейс IDispatch.
         * Увеличиваем счётчик ссылок, поскольку
         * движок получает собственную ссылку.
         */

        site->app->lpVtbl->AddRef(site->app);

        *ppiunkItem = (IUnknown *)site->app;
    }

    if ((dwReturnMask & SCRIPTINFO_ITYPEINFO) != 0)
    {
        /*
         * TypeInfo пока не реализован.
         * Для нашего JScript-объекта достаточно IDispatch.
         */

        return TYPE_E_ELEMENTNOTFOUND;
    }

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_GetDocVersionString(
    IActiveScriptSite *This,
    BSTR *pbstrVersionString
)
{
    (void)This;

    if (pbstrVersionString == NULL)
        return E_POINTER;

    *pbstrVersionString = SysAllocString(L"ScriptHost 0.1");

    return *pbstrVersionString ? S_OK : E_OUTOFMEMORY;
}

static HRESULT STDMETHODCALLTYPE Site_OnScriptTerminate(
    IActiveScriptSite *This,
    const VARIANT *pvarResult,
    const EXCEPINFO *pexcepinfo
)
{
    (void)This;
    (void)pvarResult;
    (void)pexcepinfo;

    wprintf(L"[ScriptHost] Script terminated.\n");

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_OnStateChange(
    IActiveScriptSite *This,
    SCRIPTSTATE ssScriptState
)
{
    (void)This;

    wprintf(
        L"[ScriptHost] Engine state changed: %d\n",
        (int)ssScriptState
    );

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_OnScriptError(
    IActiveScriptSite *This,
    IActiveScriptError *pScriptError
)
{
    (void)This;

    EXCEPINFO info = { 0 };

    if (pScriptError != NULL &&
        SUCCEEDED(IActiveScriptError_GetExceptionInfo(
            pScriptError,
            &info)))
    {
        wprintf(L"[JScript ERROR] ");

        if (info.bstrDescription)
            wprintf(L"%ls", info.bstrDescription);

        wprintf(L"\n");

        SysFreeString(info.bstrSource);
        SysFreeString(info.bstrDescription);
        SysFreeString(info.bstrHelpFile);
    }
    else
    {
        wprintf(L"[JScript ERROR] Unknown script error.\n");
    }

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_OnEnterScript(
    IActiveScriptSite *This
)
{
    (void)This;

    return S_OK;
}

static HRESULT STDMETHODCALLTYPE Site_OnLeaveScript(
    IActiveScriptSite *This
)
{
    (void)This;

    return S_OK;
}

/* Public constructor */

HRESULT ScriptSite_Create(
    IDispatch *app,
    IActiveScriptSite **ppSite
)
{
    if (ppSite == NULL)
        return E_POINTER;

    *ppSite = NULL;

    if (app == NULL)
        return E_INVALIDARG;

    ScriptSite *site = HeapAlloc(
        GetProcessHeap(),
        HEAP_ZERO_MEMORY,
        sizeof(ScriptSite)
    );

    if (site == NULL)
        return E_OUTOFMEMORY;

    site->iface.lpVtbl = &g_SiteVtbl;
    site->refCount = 1;

    site->app = app;

    /*
     * ScriptSite сохраняет собственную ссылку
     * на COM-объект App.
     */

    site->app->lpVtbl->AddRef(site->app);

    *ppSite = &site->iface;

    return S_OK;
}