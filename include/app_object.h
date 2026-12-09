#ifndef APP_OBJECT_H
#define APP_OBJECT_H

#include <windows.h>
#include <ole2.h>
#include <oleauto.h>

/* Создаёт COM-объект App (IDispatch). Счётчик ссылок = 1. */
HRESULT AppObject_Create(IDispatch **ppApp);

#endif