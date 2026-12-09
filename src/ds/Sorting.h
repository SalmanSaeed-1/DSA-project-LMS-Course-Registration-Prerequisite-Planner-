#ifndef SORTING_H
#define SORTING_H

// Sorting algorithms on arrays, from the class files, made into templates.
//
// Each sort takes a `before(a, b)` function that returns true when `a` must
// come before `b` (for numbers in ascending order: a < b). All three sorts
// are stable: items that are equal keep their original order.
//
//   mergeSort      Sort-Merge.cpp       O(n log n)      merit list by CGPA
//   insertionSort  Sort-Insertion.cpp   O(n^2), O(n) when almost sorted
//                                                       most demanded courses
//   bubbleSort     Sort-Bubble.cpp      O(n^2), O(n) when already sorted
//                                                       class list by name

// ---------------------------------------------------------------------------
// Merge sort (recursive)
// Changes from the class version: the two temporary halves are allocated with
// new[] instead of variable-length arrays (not standard C++, and a large
// array could overflow the stack), and the debug print inside mergeSort is
// removed.
// ---------------------------------------------------------------------------

template <typename T, typename Before>
void mergeHalves(T array[], int left, int mid, int right, Before before) {
    int n1 = mid - left + 1;   // size of the first half
    int n2 = right - mid;      // size of the second half

    T* leftArray = new T[n1];
    T* rightArray = new T[n2];
    for (int i = 0; i < n1; i++) leftArray[i] = array[left + i];
    for (int j = 0; j < n2; j++) rightArray[j] = array[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        // Take from the right half only if it must come strictly first, so
        // equal items keep their order (this is what makes the sort stable).
        if (!before(rightArray[j], leftArray[i])) {
            array[k] = leftArray[i];
            i++;
        } else {
            array[k] = rightArray[j];
            j++;
        }
        k++;
    }
    while (i < n1) array[k++] = leftArray[i++];
    while (j < n2) array[k++] = rightArray[j++];

    delete[] leftArray;
    delete[] rightArray;
}

// Sort array[left..right] (both included).
template <typename T, typename Before>
void mergeSort(T array[], int left, int right, Before before) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        mergeSort(array, left, mid, before);
        mergeSort(array, mid + 1, right, before);
        mergeHalves(array, left, mid, right, before);
    }
}

// Sort the first n items.
template <typename T, typename Before>
void mergeSort(T array[], int n, Before before) {
    mergeSort(array, 0, n - 1, before);
}

// ---------------------------------------------------------------------------
// Insertion sort
// ---------------------------------------------------------------------------

template <typename T, typename Before>
void insertionSort(T arr[], int n, Before before) {
    for (int i = 1; i < n; i++) {
        T key = arr[i];
        int j = i - 1;
        // Shift the items that must come after `key` one place to the right.
        while (j >= 0 && before(key, arr[j])) {
            arr[j + 1] = arr[j];
            j = j - 1;
        }
        arr[j + 1] = key;
    }
}

// ---------------------------------------------------------------------------
// Bubble sort
// The class version had a commented-out `break`; here the sort stops when a
// pass makes no swap, because the array is then already sorted.
// ---------------------------------------------------------------------------

template <typename T, typename Before>
void bubbleSort(T arr[], int n, Before before) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; j++) {
            if (before(arr[j + 1], arr[j])) {
                T temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

#endif // SORTING_H
