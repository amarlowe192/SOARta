// Sorting.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   Hand-written sorting algorithms and binary search over DynamicArray.
//
// PLANNED ROLE IN SOARta
//   End-of-run reports: sort tasks by finish time / priority / name, then
//   binary-search the sorted report (e.g. "first task that finished after
//   t=5").
//
// PLANNED BIG-O
//   insertionSort ... O(n^2) worst, O(n) nearly sorted, in place, stable
//   mergeSort ....... O(n log n) always, O(n) extra space, stable
//   quickSort ....... O(n log n) average, O(n^2) worst, in place, not stable
//   binarySearch .... O(log n) on sorted input
//   lowerBound ...... O(log n) first index with !(a[i] < key)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>

#include "DynamicArray.h"

template <typename T, typename Less>
void insertionSort(DynamicArray<T>& items, Less less);

template <typename T, typename Less>
void mergeSort(DynamicArray<T>& items, Less less);

template <typename T, typename Less>
void quickSort(DynamicArray<T>& items, Less less);

// Returns the index of `key`, or -1 if absent. `items` must be sorted by `less`.
template <typename T, typename Less>
long binarySearch(const DynamicArray<T>& items, const T& key, Less less);

template <typename T, typename Less>
std::size_t lowerBound(const DynamicArray<T>& items, const T& key, Less less);
