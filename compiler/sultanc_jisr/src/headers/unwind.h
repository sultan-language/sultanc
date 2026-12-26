/* <unwind.h>: the interface of the unwinder, which the C++ ABI for Itanium
 * (Exception Handling, 1.2 to 1.5) and, for 32-bit ARM, the Exception
 * Handling ABI for the Arm Architecture (7 to 9) define.
 *
 * Its symbols are visible whatever -fvisibility says, unless HIDE_EXPORTS is
 * defined.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#ifndef __CLANG_UNWIND_H
#define __CLANG_UNWIND_H

#include <stdint.h>

#ifndef HIDE_EXPORTS
#pragma GCC visibility push(default)
#endif

#if defined(__APPLE__) && __has_include_next(<unwind.h>)

/* Apple's own, all of it: some is only there for _GNU_SOURCE. */
#ifdef _GNU_SOURCE
#include_next <unwind.h>
#else
#define _GNU_SOURCE
#include_next <unwind.h>
#undef _GNU_SOURCE
#endif

#else

#if defined(__arm__) && !defined(__USING_SJLJ_EXCEPTIONS__) && !defined(__ARM_DWARF_EH__) && !defined(__SEH__)
#define __UNWIND_ARM_EHABI 1
#endif

/* Words, addresses and the numbers of the unwind tables */
typedef uintptr_t _Unwind_Word __attribute__((__mode__(__unwind_word__)));
typedef intptr_t _Unwind_Sword __attribute__((__mode__(__unwind_word__)));
typedef uintptr_t _Unwind_Ptr;
typedef uintptr_t _Unwind_Internal_Ptr;
typedef uintptr_t _uleb128_t;
typedef intptr_t _sleb128_t;

/* What the unwinder, and a personality routine, answer */
typedef enum {
  _URC_NO_REASON = 0,
  _URC_FOREIGN_EXCEPTION_CAUGHT = 1,
  _URC_FATAL_PHASE2_ERROR = 2,
  _URC_FATAL_PHASE1_ERROR = 3,
  _URC_NORMAL_STOP = 4,
  _URC_END_OF_STACK = 5,
  _URC_HANDLER_FOUND = 6,
  _URC_INSTALL_CONTEXT = 7,
  _URC_CONTINUE_UNWIND = 8,
#ifdef __UNWIND_ARM_EHABI
  _URC_OK = 0,
  _URC_FAILURE = 9
#endif
} _Unwind_Reason_Code;

/* What a personality routine is asked for */
typedef enum {
  _UA_SEARCH_PHASE = 1,
  _UA_CLEANUP_PHASE = 2,
  _UA_HANDLER_FRAME = 4,
  _UA_FORCE_UNWIND = 8,
  _UA_END_OF_STACK = 16
} _Unwind_Action;

/* The exception: the language's part, then the unwinder's own */
typedef uint64_t _Unwind_Exception_Class;
#ifdef __UNWIND_ARM_EHABI
typedef uint32_t _Unwind_EHT_Header;
typedef struct _Unwind_Control_Block _Unwind_Control_Block;
#define _Unwind_Exception _Unwind_Control_Block
typedef void (*_Unwind_Exception_Cleanup_Fn)(_Unwind_Reason_Code, _Unwind_Exception *);
struct _Unwind_Control_Block {
  uint64_t exception_class;
  void (*exception_cleanup)(_Unwind_Reason_Code, _Unwind_Control_Block *);
  struct { uint32_t reserved1, reserved2, reserved3, reserved4, reserved5; } unwinder_cache;
  struct { uint32_t sp; uint32_t bitpattern[5]; } barrier_cache;
  struct { uint32_t bitpattern[4]; } cleanup_cache;
  struct { uint32_t fnstart; _Unwind_EHT_Header *ehtp; uint32_t additional; uint32_t reserved1; } pr_cache;
  long long int : 0;
} __attribute__((__aligned__(8)));
#else
typedef struct _Unwind_Exception _Unwind_Exception;
typedef void (*_Unwind_Exception_Cleanup_Fn)(_Unwind_Reason_Code, _Unwind_Exception *);
struct _Unwind_Exception {
  _Unwind_Exception_Class exception_class;
  _Unwind_Exception_Cleanup_Fn exception_cleanup;
#if defined(__SEH__) && !defined(__USING_SJLJ_EXCEPTIONS__)
  _Unwind_Word private_[6];
#else
  _Unwind_Word private_1;
  _Unwind_Word private_2;
#endif
} __attribute__((__aligned__));
#endif

/* The functions a language gives the unwinder */
struct _Unwind_Context;
typedef _Unwind_Reason_Code (*_Unwind_Personality_Fn)(int, _Unwind_Action, _Unwind_Exception_Class, _Unwind_Exception *, struct _Unwind_Context *);
typedef _Unwind_Personality_Fn __personality_routine;
typedef _Unwind_Reason_Code (*_Unwind_Stop_Fn)(int, _Unwind_Action, _Unwind_Exception_Class, _Unwind_Exception *, struct _Unwind_Context *, void *);
typedef _Unwind_Reason_Code (*_Unwind_Trace_Fn)(struct _Unwind_Context *, void *);

/* Raising an exception, and going on after a cleanup */
#if !defined(__APPLE__) || !defined(__arm__)
_Unwind_Reason_Code _Unwind_RaiseException(_Unwind_Exception *);
_Unwind_Reason_Code _Unwind_ForcedUnwind(_Unwind_Exception *, _Unwind_Stop_Fn, void *);
_Unwind_Reason_Code _Unwind_Resume_or_Rethrow(_Unwind_Exception *);
void _Unwind_Resume(_Unwind_Exception *);
void _Unwind_DeleteException(_Unwind_Exception *);
#endif

/* The same where setjmp and longjmp unwind */
typedef struct SjLj_Function_Context *_Unwind_FunctionContext_t;
void _Unwind_SjLj_Register(_Unwind_FunctionContext_t);
void _Unwind_SjLj_Unregister(_Unwind_FunctionContext_t);
_Unwind_Reason_Code _Unwind_SjLj_RaiseException(_Unwind_Exception *);
_Unwind_Reason_Code _Unwind_SjLj_ForcedUnwind(_Unwind_Exception *, _Unwind_Stop_Fn, void *);
_Unwind_Reason_Code _Unwind_SjLj_Resume_or_Rethrow(_Unwind_Exception *);
void _Unwind_SjLj_Resume(_Unwind_Exception *);

/* The registers of a frame: 32-bit ARM's are read by class. */
#ifdef __UNWIND_ARM_EHABI
typedef uint32_t _Unwind_State;
#define _US_VIRTUAL_UNWIND_FRAME ((_Unwind_State)0)
#define _US_UNWIND_FRAME_STARTING ((_Unwind_State)1)
#define _US_UNWIND_FRAME_RESUME ((_Unwind_State)2)
#define _US_ACTION_MASK ((_Unwind_State)3)
#define _US_FORCE_UNWIND ((_Unwind_State)8)
typedef enum { _UVRSC_CORE = 0, _UVRSC_VFP = 1, _UVRSC_WMMXD = 3, _UVRSC_WMMXC = 4, _UVRSC_PSEUDO = 5 } _Unwind_VRS_RegClass;
typedef enum { _UVRSD_UINT32 = 0, _UVRSD_VFPX = 1, _UVRSD_UINT64 = 3, _UVRSD_FLOAT = 4, _UVRSD_DOUBLE = 5 } _Unwind_VRS_DataRepresentation;
typedef enum { _UVRSR_OK = 0, _UVRSR_NOT_IMPLEMENTED = 1, _UVRSR_FAILED = 2 } _Unwind_VRS_Result;
_Unwind_VRS_Result _Unwind_VRS_Get(struct _Unwind_Context *, _Unwind_VRS_RegClass, uint32_t, _Unwind_VRS_DataRepresentation, void *);
_Unwind_VRS_Result _Unwind_VRS_Set(struct _Unwind_Context *, _Unwind_VRS_RegClass, uint32_t, _Unwind_VRS_DataRepresentation, void *);
static __inline__ _Unwind_Word _Unwind_GetGR(struct _Unwind_Context *__context, int __index) {
  _Unwind_Word __value;
  _Unwind_VRS_Get(__context, _UVRSC_CORE, __index, _UVRSD_UINT32, &__value);
  return __value;
}
static __inline__ void _Unwind_SetGR(struct _Unwind_Context *__context, int __index, _Unwind_Word __value) {
  _Unwind_VRS_Set(__context, _UVRSC_CORE, __index, _UVRSD_UINT32, &__value);
}
/* The lowest bit of register 15 says that the code is Thumb's. */
static __inline__ _Unwind_Word _Unwind_GetIP(struct _Unwind_Context *__context) {
  return _Unwind_GetGR(__context, 15) & ~(_Unwind_Word)1;
}
static __inline__ void _Unwind_SetIP(struct _Unwind_Context *__context, _Unwind_Word __value) {
  _Unwind_SetGR(__context, 15, __value | (_Unwind_GetGR(__context, 15) & 1));
}
#else
_Unwind_Word _Unwind_GetGR(struct _Unwind_Context *, int);
void _Unwind_SetGR(struct _Unwind_Context *, int, _Unwind_Word);
_Unwind_Word _Unwind_GetIP(struct _Unwind_Context *);
void _Unwind_SetIP(struct _Unwind_Context *, _Unwind_Word);
#endif
_Unwind_Word _Unwind_GetIPInfo(struct _Unwind_Context *, int *);
_Unwind_Word _Unwind_GetCFA(struct _Unwind_Context *);
_Unwind_Word _Unwind_GetBSP(struct _Unwind_Context *);

/* The function of a frame, and its tables */
_Unwind_Ptr _Unwind_GetRegionStart(struct _Unwind_Context *);
void *_Unwind_GetLanguageSpecificData(struct _Unwind_Context *);
void *_Unwind_FindEnclosingFunction(void *);
_Unwind_Reason_Code _Unwind_Backtrace(_Unwind_Trace_Fn, void *);

/* Apple's unwinder has no base addresses, and registers one table at a time. */
#ifdef __APPLE__
#define __UNWIND_NOT_APPLE __attribute__((__unavailable__))
struct dwarf_eh_bases { uintptr_t tbase, dbase, func; };
void *_Unwind_Find_FDE(const void *, struct dwarf_eh_bases *);
void __register_frame(const void *);
void __deregister_frame(const void *);
void __register_frame_table(const void *) __UNWIND_NOT_APPLE;
void __register_frame_info(const void *, void *) __UNWIND_NOT_APPLE;
void __register_frame_info_bases(const void *, void *, void *, void *) __UNWIND_NOT_APPLE;
void __register_frame_info_table(const void *, void *) __UNWIND_NOT_APPLE;
void __register_frame_info_table_bases(const void *, void *, void *, void *) __UNWIND_NOT_APPLE;
void __deregister_frame_info(const void *) __UNWIND_NOT_APPLE;
void __deregister_frame_info_bases(const void *) __UNWIND_NOT_APPLE;
#else
#define __UNWIND_NOT_APPLE
#endif
_Unwind_Ptr _Unwind_GetTextRelBase(struct _Unwind_Context *) __UNWIND_NOT_APPLE;
_Unwind_Ptr _Unwind_GetDataRelBase(struct _Unwind_Context *) __UNWIND_NOT_APPLE;

#undef __UNWIND_NOT_APPLE
#undef __UNWIND_ARM_EHABI
#endif

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif

#endif
