#ifndef SCRIPT_RUNNER_H
#define SCRIPT_RUNNER_H

#include <windows.h>

HRESULT ScriptRunner_RunExpression(const wchar_t *code);

HRESULT ScriptRunner_RunCode(const wchar_t *code);

HRESULT ScriptRunner_RunFile(const wchar_t *filePath);

#endif