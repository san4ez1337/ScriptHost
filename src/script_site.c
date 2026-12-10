#include <stdio.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <activscp.h>
#include <stdlib.h>
#include <wchar.h>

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

static void PrintWideString(const wchar_t *text);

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

    if (_wcsicmp(pstrName, L"App") != 0)
        return TYPE_E_ELEMENTNOTFOUND;

    if ((dwReturnMask & SCRIPTINFO_IUNKNOWN) != 0)
    {
        if (ppiunkItem == NULL)
            return E_POINTER;

        *ppiunkItem = NULL;
    }

    if ((dwReturnMask & SCRIPTINFO_ITYPEINFO) != 0)
    {
        if (ppti == NULL)
            return E_POINTER;

        *ppti = NULL;

        /*
         * App предоставляет IDispatch,
         * но не предоставляет ITypeInfo.
         */
        return TYPE_E_ELEMENTNOTFOUND;
    }

    if ((dwReturnMask & SCRIPTINFO_IUNKNOWN) != 0)
    {
        if (site->app == NULL)
            return E_UNEXPECTED;

        return site->app->lpVtbl->QueryInterface(
            site->app,
            &IID_IUnknown,
            (void **)ppiunkItem
        );
    }

    return E_INVALIDARG;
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

    if (pScriptError == NULL)
        return E_POINTER;

    EXCEPINFO info = { 0 };

    DWORD sourceContext = 0;
    ULONG lineNumber = 0;
    LONG characterPosition = 0;

    BSTR sourceLine = NULL;

    HRESULT infoHr =
        pScriptError->lpVtbl->GetExceptionInfo(
            pScriptError,
            &info
        );

    HRESULT positionHr =
        pScriptError->lpVtbl->GetSourcePosition(
            pScriptError,
            &sourceContext,
            &lineNumber,
            &characterPosition
        );
        (void)sourceContext;

    HRESULT lineHr =
        pScriptError->lpVtbl->GetSourceLineText(
            pScriptError,
            &sourceLine
        );

    wprintf(L"\n[JScript ERROR]\n");

    if (SUCCEEDED(infoHr) && info.bstrDescription != NULL)
    {
        printf("Description: ");
        fflush(stdout);

        PrintWideString(info.bstrDescription);
        PrintWideString(L"\n");
    }

    if (SUCCEEDED(positionHr))
    {
        wprintf(
            L"Line: %lu\n",
            (unsigned long)(lineNumber + 1)
        );

        wprintf(
            L"Position: %ld\n",
            (long)(characterPosition + 1)
        );
    }

    if (SUCCEEDED(lineHr) && sourceLine != NULL)
        wprintf(L"Source: %ls\n", sourceLine);

    SysFreeString(info.bstrSource);
    SysFreeString(info.bstrDescription);
    SysFreeString(info.bstrHelpFile);
    SysFreeString(sourceLine);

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

static void PrintWideString(const wchar_t *text)
{
    if (text == NULL)
        return;

    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    DWORD mode;

    if (GetConsoleMode(hConsole, &mode))
    {
        DWORD written;

        WriteConsoleW(
            hConsole,
            text,
            (DWORD)wcslen(text),
            &written,
            NULL
        );

        return;
    }

    /* Если вывод перенаправлен в файл или конвейер — UTF-8. */
    int size = WideCharToMultiByte(
        CP_UTF8,
        0,
        text,
        -1,
        NULL,
        0,
        NULL,
        NULL
    );

    if (size <= 1)
        return;

    char *buffer = malloc((size_t)size);

    if (buffer == NULL)
        return;

    WideCharToMultiByte(
        CP_UTF8,
        0,
        text,
        -1,
        buffer,
        size,
        NULL,
        NULL
    );

    fwrite(buffer, 1, (size_t)(size - 1), stdout);

    free(buffer);
}
