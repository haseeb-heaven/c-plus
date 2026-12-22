template <typename T>
bool swap_values(T *a, T *b)
{
    T temporary = *a;
    *a = *b;
    *b = temporary;
    return true;
}
