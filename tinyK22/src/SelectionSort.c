/*
 * SelectionSort.c
 *
 *  based on:
 *  https://www.geeksforgeeks.org/selection-sort/
 */

#include "SelectionSort.h"
#include "fsl_common.h"

#if SORT_CONFIG_RUN_FROM_RAM
  /* Sektion CodeQuickAccess liegt in .data, wird beim Start ins RAM kopiert */
  #define SORT_FUNC(f)  AT_QUICKACCESS_SECTION_CODE(f)
#else
  #define SORT_FUNC(f)  f
#endif

// C program to sort the array in an
// ascending order using selection sort

// Function to perform Selection Sort
SORT_FUNC(void selectionSort(int arr[], int n))  {
  int i, j, min_idx;

  // One by one move boundary of
  // unsorted subarray
  for (i = 0; i < n - 1; i++) {
    // Find the minimum element in unsorted array
    min_idx = i;
    for (j = i + 1; j < n; j++) {
      if (arr[j] < arr[min_idx]) {
        min_idx = j;
      }
    }
    // Swap the found minimum element
    // with the first element
    int tmp;
    tmp = arr[min_idx];
    arr[min_idx] = arr[i];
    arr[i] = tmp;
  }
}
