---
title: Release notes of the 4.0.8 version of `TFEL`, `MFront` and `MTest`
author: Thomas Helfer
date: 2025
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

The page describes the new functionalities of Version 4.0.8 of the
`TFEL` project.

This version was released on December 17, 2026 along with:

- [Version 3.0.18](release-notes-3.0.18.html),
- [Version 3.1.18](release-notes-3.1.18.html),
- [Version 3.2.15](release-notes-3.2.15.html),
- [Version 3.3.10](release-notes-3.3.10.html),
- [Version 3.4.11](release-notes-3.4.11.html)

and inherits from all fixes from those releases.

# Issues fixed

## Issue 1039: [mfront] consistent tangent operator is ill-declared for scalars when using quantities.

For more details, see <https://github.com/thelfer/tfel/issues/1093>.
