---
title: "mfront-doc: a documentation generator from MFront files"
author: Helfer Thomas
date: 19/08/2015
lang: en-EN
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

# Description

`mfront-doc` allows the user to extract the documentation out of
`MFront` files. `mfront-doc` generates files in `pandoc`
[markdown format](http://pandoc.org/demo/example9/pandocs-markdown.html). These
files can be processed using [`pandoc`](http://pandoc.org/) and be
converted to one of the many file formats supported by
[`pandoc`](http://pandoc.org/), including
[`LaTeX`](https://www.latex-project.org), `html` or various Word processor
formats: Microsoft Word
[docx](http://www.microsoft.com/interop/openup/openxml/default.aspx),
OpenOffice/LibreOffice
[ODT](http://en.wikipedia.org/wiki/OpenDocument).

Two kinds of documentations can be generated from `mfront-doc`:

- The `web` documentation generates a file containing a shorter
  description of the `MFront` file followed by the content of the initial
  file. This documentation is useful for creating web pages
  describing the content of a material management project.
- The `full` documentation gives a full description of the `MFront`
  file. It contains in particular the whole description of the inputs
  of the behaviours and the default values of the parameters.

# A minimalistic Example

The `web` documentation generated from the
[Norton.mfront](img/Norton.mfront) file can be found:

- in `html` format [here](Norton-web.html).
- in `docx` format [here](img/Norton-web.docx).
- in `odt`  format [here](img/Norton-web.odt).
- in `pdf`  format [here](img/Norton-web.pdf).

The `full` documentation generated from the
[same file](Norton-mfront.html) can be found:

- in `html` format [here](Norton-full.html).
- in `docx` format [here](img/Norton-full.docx).
- in `odt`  format [here](img/Norton-full.odt).
- in `pdf`  format [here](img/Norton-full.pdf).

<!-- Local IspellDict: english -->
