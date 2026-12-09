/*
 * SelectionSort.h
 *
 *  Based on:
 *  https://www.geeksforgeeks.org/selection-sort/
 */

#ifndef SELECTIONSORT_H_
#define SELECTIONSORT_H_

/* 1: selectionSort aus dem RAM ausfuehren (SRAM_L am Code-Bus, keine Flash-Wartezyklen, JV-T13).
 * 0: aus dem Flash (bis JV-T12). */
#define SORT_CONFIG_RUN_FROM_RAM  (1)

void selectionSort(int arr[], int n);

#endif /* SELECTIONSORT_H_ */
