# dfreernet C++ API

The API follows the existing application boundaries:

- `src/document`: versioned R-net documents, layouts and stored values.
- `src/catalog`: parameter definitions and storage catalogs.
- `src/pe`: bounded PE resource inspection.
- `src/can`: transport interfaces, bounded repository reads and verified writes.
- `src/qt`: desktop configuration editor, view models and platform services.
- `qt_attendant`: Linux BGM registration, control, seating and shared rendering.
- `qt_attendant/ble`: authenticated BLE session and ordered metadata assembly.
- `qt_bgm_remote`: BLE remote client and remote window.
- `qt_iredit`: IR menu documents, serialization and editor.
- `wine`: C ABI adapter, message types and native CAN proxy.
- `tests/internal`: individual test fixtures and fake services.

Each independent class or record has a matching `ClassName.h` and
`ClassName.cpp`. Headers define interfaces; implementations live in their class
units. Functional headers contain related free functions, enumerations or
compile-time constants. `internal` directories contain implementation details.

Templates and functions requiring constant evaluation remain in headers.
Nested types belong to their owning class. Function-local aggregate records
have no independent interface or lifetime and stay at their use site. See the
[structure rules](CPP-STRUCTURE.md) for exceptions and verification.

The API does not change the control protocol or permit automatic hardware tests.
