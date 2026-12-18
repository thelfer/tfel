---
title: Release notes of the 5.1.1 version of `TFEL`, `MFront` and `MTest`
author: Thomas Helfer
date: 2024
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

The page describes the new functionalities of Version 5.1.1 of the
`TFEL` project.

This version was released on December 17, 2026 along with:

- [Version 3.0.18](release-notes-3.0.18.html),
- [Version 3.1.18](release-notes-3.1.18.html),
- [Version 3.2.15](release-notes-3.2.15.html),
- [Version 3.3.10](release-notes-3.3.10.html),
- [Version 3.4.11](release-notes-3.4.11.html),
- [Version 4.0.8](release-notes-4.0.8.html),
- [Version 4.1.7](release-notes-4.1.7.html),
- [Version 4.2.6](release-notes-4.2.6.html),
- [Version 5.0.3](release-notes-5.0.3.html).

and inherits from all fixes from those releases.

# Issues fixed

## Issue 1048: [tfel-home] fix `--tfel-home`

For more details, see <https://github.com/thelfer/tfel/issues/1048>

## Issue 963: Fix `CoalescedView` class and `map` function with `llvm-22.1.3`

For more details, see <https://github.com/thelfer/tfel/issues/963>

## Issue 947: [mfront] Warnings in Windows

For more details, see <https://github.com/thelfer/tfel/issues/947>

## Issue 913: `env.sh.in` shall not define the `PYTHONPATH`

For more details, see <https://github.com/thelfer/tfel/issues/913>

## Issue 911: [mfront] include of the slip-systems are not properly handled when the slip systems are generated for a behaviour variable

For more details, see <https://github.com/thelfer/tfel/issues/911>

## Issue 908: [tfel-math] mutable value-access operators in `CoalescedView` shall be disabled for const views 

For more details, see <https://github.com/thelfer/tfel/issues/908>
