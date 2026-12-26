#ifndef ITURHFPROP_ARRAY_MEMORY_H_
#define ITURHFPROP_ARRAY_MEMORY_H_

#include <cstdlib>
#include <type_traits>

// Arrays of pointers to arrays, such as double*** for three dimensions. The
// number of dimensions follows from the type and dim holds the size of each.
// The PathData and NoiseParams structures use them for their tables.

// Frees an array made by AllocateArray(). The size of the last dimension is not
// used. A null array is ignored.
template <typename T>
void FreeArray(T* array, const int* dim) {
  if (array == nullptr) return;
  if constexpr (std::is_pointer_v<T>) {
    for (int i = 0; i < dim[0]; i++) FreeArray(array[i], dim + 1);
  }
  std::free(array);
}

// Returns a zeroed array, or nullptr if there is not enough memory. T is the
// type of the elements of the first dimension: double** gives a double***.
template <typename T>
T* AllocateArray(const int* dim) {
  T* array = static_cast<T*>(std::calloc(dim[0], sizeof(T)));
  if constexpr (std::is_pointer_v<T>) {
    if (array == nullptr) return nullptr;
    for (int i = 0; i < dim[0]; i++) {
      array[i] = AllocateArray<std::remove_pointer_t<T>>(dim + 1);
      if (array[i] == nullptr) {
        FreeArray(array, dim);
        return nullptr;
      }
    }
  }
  return array;
}

#endif  // ITURHFPROP_ARRAY_MEMORY_H_
