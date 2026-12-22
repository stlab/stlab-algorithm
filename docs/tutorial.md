# Reverse an intrusive node sequence

If you're a C++ developer familiar with pointers and iterators, this tutorial
shows you how to reverse a singly linked sequence without moving its nodes or
changing their stored values. You build a forward iterator, customize its
successor link, and run a three-node example.

An *intrusive* sequence stores its links inside the nodes themselves. You own
the nodes and keep them alive while the algorithms use them. This tutorial
uses stack-allocated nodes; it doesn't build an owning container.

## Before you begin

You need the following:

- A checkout of the STLab Algorithm repository.
- A configured C++20 compiler, CMake 3.24 or later, and Ninja.
- Access to the build dependencies, either through the configured CPM cache or
  an internet connection during CMake configuration.

Run the commands from the repository root. On Windows, use a Visual Studio
developer terminal so CMake can find the compiler and standard library.
The tutorial uses the build tree; you don't need to install the library.

The complete source is `examples\node_reversal.cpp`. Use that file as your
working example. The code sections form a single program in the order shown.

## 1. Define the node

Start `node_reversal.cpp` with the headers and node definition:

@snippet node_reversal.cpp node

Each node holds an integer and a pointer to its successor. A null link marks
the end of the sequence. The library doesn't allocate or destroy these nodes.

## 2. Add a forward iterator

Append an iterator that follows the successor links:

@snippet node_reversal.cpp iterator

Dereferencing the iterator returns the node's stored integer. Incrementing it
moves to the next node, and equality compares node positions. A
value-initialized iterator represents the end.

Don't dereference or increment the end iterator. Keep the nodes at stable
addresses for as long as their iterators and links are in use.

## 3. Customize the successor link

Append a specialization of `stlab::unsafe::set_next_fn`:

@snippet node_reversal.cpp customization

The hook changes `x`'s successor to `y`. It doesn't assign a different integer
to either node. The version-namespace macros place the specialization beside
the library's template, and the `static_assert` checks that the iterator meets
the syntactic requirements of `stlab::forward_node_iterator`.

The `unsafe` namespace signals caller-established safety requirements. Here,
`x` must refer to a live, writable node. The successor `y` can refer to another
live node or to the null end position.

## 4. Reverse the links

Append the output helper and `main` function:

@snippet node_reversal.cpp reversal

The initial links are `first -> second -> third -> end`. The call to
`reverse_nodes` changes them to `third -> second -> first -> end` and returns
the iterator to `third`.

Save that return value: the iterator that originally pointed to `first` still
points to the same node, which is the tail after reversal. The assertions
check both the resulting links and the unchanged values in the original nodes.
The exception handler reports standard exceptions and returns a failing exit
status.

The input must be a finite, valid range whose nodes remain alive throughout
the call. Reversal performs one pass and one link update per node, holding a
constant number of iterators. Your iterator and link-customization costs are
additional.

## 5. Build and verify the example

1. Configure the test preset:

   ```text
   cmake --preset=test
   ```

   This generates the configuration header and enables tests and examples.
   The preset uses a debug build, so the example's assertions are enabled.

2. Build the tutorial executable:

   ```text
   cmake --build --preset=test --target node_reversal
   ```

   The `node_reversal` target builds the same source used in this tutorial.

3. Run the example through CTest:

   ```text
   ctest --preset=test -R "^node_reversal$" --verbose
   ```

   Confirm that the test passes and that its output includes these two lines
   (CTest adds a test-number prefix):

   ```text
   Before: 1 2 3
   After: 3 2 1
   ```

All nodes have automatic storage duration, so they are destroyed when `main`
returns. The example creates no data files or dynamically allocated nodes
to clean up.

## What's next

See @ref stlab_algorithm_node_reverse "Node reversal algorithms" to reverse a
range onto a separate tail with `reverse_append`. For link insertion and
removal operations, see @ref stlab_iterator_set_next "Node link operations".
