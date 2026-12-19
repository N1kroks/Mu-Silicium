#ifndef _DYNAMIC_ARRAY_LIB_H_
#define _DYNAMIC_ARRAY_LIB_H_

#include <Library/MemoryAllocationLib.h>

typedef struct {
  UINTN  Count;
  UINTN  Capacity;
} DYNAMIC_ARRAY_HEADER;

#define DYN_ARR_HEADER(arr) \
  ((DYNAMIC_ARRAY_HEADER *)(VOID *)(arr) - 1)

#define DYN_ARR_LEN(arr) \
  ((arr) == NULL ? 0 : DYN_ARR_HEADER (arr)->Count)

#define DYN_ARR_APPEND(arr, x)                                                        \
  do {                                                                                \
    DYNAMIC_ARRAY_HEADER  *Header;                                                    \
    UINTN                 OldSize;                                                    \
    UINTN                 NewSize;                                                    \
                                                                                      \
    if ((arr) == NULL) {                                                              \
      NewSize = sizeof (DYNAMIC_ARRAY_HEADER) + sizeof (*(arr)) * 32;                 \
      Header  = AllocatePool (NewSize);                                               \
      ASSERT (Header != NULL);                                                        \
      if (Header == NULL) {                                                           \
        break;                                                                        \
      }                                                                               \
      Header->Count    = 0;                                                           \
      Header->Capacity = 32;                                                          \
      (arr)            = (VOID *)(Header + 1);                                        \
    }                                                                                 \
                                                                                      \
    Header = DYN_ARR_HEADER (arr);                                                    \
    if (Header->Count >= Header->Capacity) {                                          \
      OldSize           = sizeof (DYNAMIC_ARRAY_HEADER) + sizeof (*(arr)) * Header->Capacity; \
      Header->Capacity *= 2;                                                          \
      NewSize           = sizeof (DYNAMIC_ARRAY_HEADER) + sizeof (*(arr)) * Header->Capacity; \
      Header            = ReallocatePool (OldSize, NewSize, Header);                  \
      ASSERT (Header != NULL);                                                        \
      if (Header == NULL) {                                                           \
        break;                                                                        \
      }                                                                               \
      (arr) = (VOID *)(Header + 1);                                                   \
    }                                                                                 \
                                                                                      \
    (arr)[Header->Count++] = (x);                                                     \
  } while (0)

#define DYN_ARR_FREE(arr)                                                             \
  do {                                                                                \
    if ((arr) != NULL) {                                                              \
      FreePool (DYN_ARR_HEADER (arr));                                                \
      (arr) = NULL;                                                                   \
    }                                                                                 \
  } while (0)

#define DYN_ARR_FOREACH(Type, iter, arr)                                              \
  for (Type *iter = (arr); (arr) != NULL && iter < (arr) + DYN_ARR_LEN (arr); iter++)

#endif /* _DYNAMIC_ARRAY_LIB_H_ */