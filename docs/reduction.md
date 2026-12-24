# Reduce values

This tutorial shows C++ developers how to combine a sequence while preserving
operand order. It assumes you have completed
[Get started with STLab Algorithm](getting-started.md).

Replace `main.cpp` with this program:

```cpp
#include <stlab/algorithm/reduce.hpp>

#include <array>
#include <functional>
#include <iostream>
#include <string>

int main() {
    std::array values{std::string{"a"}, std::string{}, std::string{"b"},
                      std::string{"c"}};
    auto combined = stlab::reduce_balanced(
        values, std::plus<std::string>{}, std::string{});
    auto left_fold = stlab::reduce_nonzeros(
        values, std::plus<std::string>{}, std::string{});
    std::cout << "Balanced: " << combined << '\n';
    std::cout << "Left fold: " << left_fold << '\n';
}
```

Rebuild and run the test as in [Get started with STLab Algorithm](getting-started.md).
Confirm that the output includes:

```text
Balanced: abc
Left fold: abc
```

The empty string is the two-sided identity for concatenation. Both algorithms
skip identity-valued inputs. `reduce_nonzeros` combines the remaining values
from left to right. `reduce_balanced` preserves their order but groups them
using a binary counter; its operation must be associative. Identity-valued
intermediate results are also omitted from the balanced reduction.

The third argument supplies the identity explicitly. You can omit it when
`stlab::identity_element` supplies an identity for the operation, such as
`std::plus<int>` or `std::multiplies<int>`. Empty and all-identity input returns
the identity. Choose an operation and identity that meet the reference
requirements; equality must recognize the identity.

See @ref stlab_numeric_algorithms "Generalized numeric algorithms" for
reduction and adjacent-difference operations, and
@ref stlab_function_objects "Function objects" for identity customization.
