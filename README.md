# CoraJS

## Brief
An _ECMAScript 1_ implementation written with C23 for fun and showcasing purposes. It is focused on eventually implementing a sane subset of ES1 with a few features from later standards, and it must perform decently (about 70% QuickJS score on Richards)

## Requirements
 - C23 supporting C compiler toolchain
 - CMake 3.31+

## Caveats
 - Backports from ES3-ES5: `undefined`, `instanceof`, some `Array` and `Object` methods.
 - No `with`.
 - No ASI.
 - No `'use strict'`.
 - No lambdas.
 - ASCII support only!

## References
 - [ES1 Specification](https://ecma-international.org/wp-content/uploads/ECMA-262_1st_edition_june_1997.pdf)

## TODOs
 - Finish initial BCC.
 - Add support for pre-initializing global object in global `this`.
    - Global object mutably views the bottom N slots of VM stack which has copied values of `program.globals`.
    - All global variable get/set operations must then offset from `vm_ctx.stack[0]`.
