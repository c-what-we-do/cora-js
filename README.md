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

## TO-DO's:
 1. add specialized JSString which remembers its content hash, length, and data alongside deleter.
 2. add object deleter.
 3. don't add closure deleter (as closures don't own their upvalues, as upvalues are all linked from highest frame to bottom frame).
 4. finish shape manager.