#pragma once

#if defined(__UNREAL__) && !defined(DLLEXPORT)
#if defined(_MSC_VER)
#define DLLEXPORT __declspec(dllexport)
#define DLLIMPORT __declspec(dllimport)
#else
#define DLLEXPORT __attribute__((visibility("default")))
#define DLLIMPORT __attribute__((visibility("default")))
#endif
#endif

#ifndef HYPERIONDOMAIN_API
#define HYPERIONDOMAIN_API
#endif
