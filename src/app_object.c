#define _CRT_SECURE_NO_WARNINGS

#include <stdlib.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <stdio.h>

#include "app_object.h"

#define DISPID_LOG         1
#define DISPID_SUM         2
#define DISPID_GET_VALUE   3
#define DISPID_SAVE_RESULT 4

/* ---- функции основной программы (обычный C) ---- */
static int  AppSum(int a, int b) { return a + b; }
static int  AppGetValue(void)    { return 42; }
static void AppLog(const wchar_t *msg) { wprintf(L"[App.Log] %ls\n", msg); }
static int  AppSaveResult(int v) {
    FILE *f = fopen("result.txt", "w");
    if (!f) return 0;
    fprintf(f, "%d\n", v);
    fclose(f);
    return 1;
}

/* ---- структура COM-объекта ---- */
typedef struct AppObject AppObject;
typedef struct AppObjectVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(AppObject*, REFIID, void**);
    ULONG   (STDMETHODCALLTYPE *AddRef)(AppObject*);
    ULONG   (STDMETHODCALLTYPE *Release)(AppObject*);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfoCount)(AppObject*, UINT*);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfo)(AppObject*, UINT, LCID, ITypeInfo**);
    HRESULT (STDMETHODCALLTYPE *GetIDsOfNames)(AppObject*, REFIID, LPOLESTR*, UINT, LCID, DISPID*);
    HRESULT (STDMETHODCALLTYPE *Invoke)(AppObject*, DISPID, REFIID, LCID,
                                        WORD, DISPPARAMS*, VARIANT*, EXCEPINFO*, UINT*);
} AppObjectVtbl;

struct AppObject {
    const AppObjectVtbl *lpVtbl;
    LONG refCount;
};

/* ---- IUnknown ---- */
static HRESULT STDMETHODCALLTYPE App_QueryInterface(AppObject *This, REFIID riid, void **ppv) {
    if (!ppv) return E_POINTER;
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IDispatch)) {
        *ppv = This;
        This->lpVtbl->AddRef(This);
        return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE App_AddRef(AppObject *This) {
    return (ULONG)InterlockedIncrement(&This->refCount);
}
static ULONG STDMETHODCALLTYPE App_Release(AppObject *This) {
    LONG n = InterlockedDecrement(&This->refCount);
    if (n == 0) free(This);
    return (ULONG)n;
}

/* ---- IDispatch ---- */
static HRESULT STDMETHODCALLTYPE App_GetTypeInfoCount(AppObject *This, UINT *pctinfo) {
    if (!pctinfo) return E_POINTER;
    *pctinfo = 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE App_GetTypeInfo(AppObject *This, UINT i, LCID lcid, ITypeInfo **pp) {
    if (pp) *pp = NULL;
    return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE App_GetIDsOfNames(AppObject *This, REFIID riid,
        LPOLESTR *names, UINT cNames, LCID lcid, DISPID *ids) {
    if (!names || !ids || cNames < 1) return E_INVALIDARG;
    ids[0] = DISPID_UNKNOWN;
    if      (_wcsicmp(names[0], L"Log")        == 0) ids[0] = DISPID_LOG;
    else if (_wcsicmp(names[0], L"Sum")        == 0) ids[0] = DISPID_SUM;
    else if (_wcsicmp(names[0], L"GetValue")   == 0) ids[0] = DISPID_GET_VALUE;
    else if (_wcsicmp(names[0], L"SaveResult") == 0) ids[0] = DISPID_SAVE_RESULT;
    else return DISP_E_UNKNOWNNAME;
    return S_OK;
}

static HRESULT ArgToInt(VARIANT *src, LONG *out) {
    VARIANT tmp;
    VariantInit(&tmp);
    HRESULT hr = VariantChangeType(&tmp, src, 0, VT_I4);
    if (SUCCEEDED(hr)) *out = V_I4(&tmp);
    VariantClear(&tmp);
    return hr;
}

static HRESULT STDMETHODCALLTYPE App_Invoke(AppObject *This, DISPID id, REFIID riid,
        LCID lcid, WORD flags, DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ex, UINT *argErr) {
    LONG a, b;
    if (!(flags & (DISPATCH_METHOD | DISPATCH_PROPERTYGET)))
        return DISP_E_MEMBERNOTFOUND;

    switch (id) {
    case DISPID_LOG: {
        VARIANT s;
        if (dp->cArgs != 1) return DISP_E_BADPARAMCOUNT;
        VariantInit(&s);
        if (FAILED(VariantChangeType(&s, &dp->rgvarg[0], 0, VT_BSTR))) {
            if (argErr) *argErr = 0;
            return DISP_E_TYPEMISMATCH;
        }
        AppLog(V_BSTR(&s));
        VariantClear(&s);
        return S_OK;
    }
    case DISPID_SUM:
        if (dp->cArgs != 2) return DISP_E_BADPARAMCOUNT;
        if (FAILED(ArgToInt(&dp->rgvarg[1], &a))) { if (argErr) *argErr = 1; return DISP_E_TYPEMISMATCH; }
        if (FAILED(ArgToInt(&dp->rgvarg[0], &b))) { if (argErr) *argErr = 0; return DISP_E_TYPEMISMATCH; }
        if (res) { V_VT(res) = VT_I4; V_I4(res) = AppSum(a, b); }
        return S_OK;
    case DISPID_GET_VALUE:
        if (dp->cArgs != 0) return DISP_E_BADPARAMCOUNT;
        if (res) { V_VT(res) = VT_I4; V_I4(res) = AppGetValue(); }
        return S_OK;
    case DISPID_SAVE_RESULT:
        if (dp->cArgs != 1) return DISP_E_BADPARAMCOUNT;
        if (FAILED(ArgToInt(&dp->rgvarg[0], &a))) { if (argErr) *argErr = 0; return DISP_E_TYPEMISMATCH; }
        if (!AppSaveResult(a)) return E_FAIL;
        return S_OK;
    }
    return DISP_E_MEMBERNOTFOUND;
}

static const AppObjectVtbl g_AppVtbl = {
    App_QueryInterface, App_AddRef, App_Release,
    App_GetTypeInfoCount, App_GetTypeInfo, App_GetIDsOfNames, App_Invoke
};

static AppObject *AppObject_New(void) {
    AppObject *obj = (AppObject*)malloc(sizeof(AppObject));
    if (!obj) return NULL;
    obj->lpVtbl = &g_AppVtbl;
    obj->refCount = 1;
    return obj;
}

/* Публичная функция: возвращает объект App как IDispatch* (refCount = 1).
   Раскладка AppObject совпадает с IDispatch: первым идёт lpVtbl. */
HRESULT AppObject_Create(IDispatch **ppApp) {
    AppObject *obj;
    if (!ppApp) return E_POINTER;
    *ppApp = NULL;
    obj = AppObject_New();
    if (!obj) return E_OUTOFMEMORY;
    *ppApp = (IDispatch*)obj;
    return S_OK;
}