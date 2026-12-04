# Microsoft STL source locations

The 17 headers under `stl/inc` come from Microsoft STL commit `c873cf01323f2f37ce3021f344d905dc84411fe3`. The ledger identifies 713 linked function addresses in these headers. The normal build uses its toolchain's standard library. [Upstream revision](https://github.com/microsoft/STL/tree/c873cf01323f2f37ce3021f344d905dc84411fe3) · [License](LICENSE.txt) · [Notices](NOTICE.txt)

The source ledger gives the definition and a translation unit that instantiates it. Most entries match the original decorated name. For local lambdas, Clang and MSVC can number the same lambda or its enclosing scope differently. The file-browser sort helpers share the comparator from `FileBrowser::Refresh`. The compiler pass used the full upstream header directory, Clang 19 targeting `i686-pc-windows-msvc`, C++20, `_ITERATOR_DEBUG_LEVEL=0`, `_HAS_EXCEPTIONS=0` and `_USE_STD_VECTOR_ALGORITHMS=0`. The definition locations come from the emitted LLVM debug information. An anchor beginning with `@N` identifies the exact text at line N when multiple definitions have the same opening line. [Source ledger](../../meta/source_evidence.tsv)

The revision is a source candidate. Decorated names and definition locations identify the template and its arguments. Establishing the original header revision and checking emitted behavior remain open.
