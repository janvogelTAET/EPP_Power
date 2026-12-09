/*
 * SelectionSort.h
 *
 *  Based on:
 *  https://www.geeksforgeeks.org/selection-sort/
 */

#ifndef SELECTIONSORT_H_
#define SELECTIONSORT_H_

/* 1: selectionSort aus dem RAM ausfuehren (SRAM_L am Code-Bus, keine Flash-Wartezyklen, T16).
 * 0: aus dem Flash. Gemessen (T16 gegen T15): RAM nicht schneller, +16 % Strom beim Sortieren, darum 0. */
#define SORT_CONFIG_RUN_FROM_RAM  (0)

void selectionSort(int arr[], int n);

#endif /* SELECTIONSORT_H_ */
