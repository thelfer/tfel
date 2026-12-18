---
title: Release notes of the 5.0.3 version of `TFEL`, `MFront` and `MTest`
author: Thomas Helfer
date: 2026
lang: en-EN
numbersections: true
documentclass: article
from: markdown+tex_math_single_backslash
geometry:
  - margin=2cm
papersize: a4
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

The page describes the new functionalities of Version 5.0.3 of the
`TFEL` project.

This version was released on December 17, 2026 along with:

- [Version 3.0.18](release-notes-3.0.18.html),
- [Version 3.1.18](release-notes-3.1.18.html),
- [Version 3.2.15](release-notes-3.2.15.html),
- [Version 3.3.10](release-notes-3.3.10.html),
- [Version 3.4.11](release-notes-3.4.11.html),
- [Version 4.0.8](release-notes-4.0.8.html),
- [Version 4.1.7](release-notes-4.1.7.html),
- [Version 4.2.6](release-notes-4.2.6.html).

and inherits from all fixes from those releases.

# Issues fixed

## Issue 975: Fix `fpclassify` for `long double`
￼

For more details, see <https://github.com/thelfer/tfel/issues/975>

## Issue 965: [clang] Fix declaration of `reportContractViolation` when compiling with `clang++` and `CUDA` offloading

For more details, see <https://github.com/thelfer/tfel/issues/965>

## Issue 918: `TFEL` fails to compile with older compilers since version 5.0.2

For more details, see <https://github.com/thelfer/tfel/issues/918>

## Issue 917: Fix `TFELMFrontStaticConfig.cmake.in` and `TFELMaterialStaticConfig.cmake.in`

For more details, see <https://github.com/thelfer/tfel/issues/917>

## Issue 897: [python-bindings] `makeConstraintOptions` is not properly wrapped

For more details, see <https://github.com/thelfer/tfel/issues/897>
