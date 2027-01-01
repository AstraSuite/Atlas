# Third-Party Software Notices & Licenses

This project incorporates components, fonts, and assets from third-party open source projects.

---

### 1. Chromium Components

- **Copyright:** (c) 2014 The Chromium Authors. All rights reserved.
- **License:** BSD 3-Clause License

```
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

   * Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.
   * Redistributions in binary form must reproduce the above
copyright notice, this list of conditions and the following disclaimer
in the documentation and/or other materials provided with the
distribution.
   * Neither the name of Google Inc. nor the names of its
contributors may be used to endorse or promote products derived from
this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

### 2. Material Symbols Rounded

- **Copyright:** Google LLC
- **License:** Apache License, Version 2.0

```
Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0
```

---

### 3. Google Sans Flex

- **Copyright:** Google LLC
- **License:** SIL Open Font License, Version 1.1

---

### 4. caelestia-shell components

- **Source:** [caelestia-shell](https://github.com/caelestia-dots/shell), revision `30089ef7`
- **Copyright:** (c) the caelestia-shell contributors
- **License:** GNU General Public License v3.0 or later (the same as Atlas; see `LICENSE`)

`src/vendor/caelestia/` holds C++ copied from caelestia-shell's `plugin/src/Caelestia/`:
Blobs (`BlobGroup`, `BlobRect`, `BlobInvertedRect`, their material and shaders),
`LazyGridView`/`LazyListView`/`LazyViewBase`, `AnimatedRepeater`, `ButtonRow`, `WavyLine`, `LinearIndicatorManager`,
`FilterModel`, and `CUtils`. Each file is unchanged apart from a header naming its origin,
except `CUtils`, which keeps only the helpers Atlas uses. Atlas's file-dialog look is
based on caelestia-shell's file picker, and QML adapted from it carries a note saying so.
Atlas does not need caelestia-shell, caelestia-lib or Quickshell installed.

---

### 5. M3Shapes

- **Source:** [m3shapes](https://github.com/soramanew/m3shapes), revision `8a6fe89`
- **Copyright:** (c) soramanew and the M3Shapes contributors
- **License:** Apache License, Version 2.0 (full text in `third_party/m3shapes/LICENSE`)

`third_party/m3shapes/` is M3Shapes' source, unchanged, built by Atlas's own
`CMakeLists.txt` into a static QML module imported as `AtlasShapes`.

---

### 6. KDE Frameworks and Qt

Atlas links KDE Frameworks 6 (KIO, Solid, KFileMetaData, KBookmarks, KService, KCoreAddons,
KConfig) and Qt 6 dynamically, under the LGPL-2.1-or-later / LGPL-3.0 terms of those libraries.
